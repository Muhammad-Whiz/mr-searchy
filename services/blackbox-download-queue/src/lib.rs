//! Blackbox — bounded download coordination.
//!
//! Domain core for the download manager foundation (Milestone 1) and the
//! download coordinator Rust subsystem (Phase-1 architecture). Every queue is
//! bounded by construction; states form an explicit, tested state machine:
//!
//!   Queued -> Active -> Done
//!              |  ^
//!      Paused <+-+ (resume re-enters Queued if capacity allows)
//!   Any     -> Failed
//!
//! The Chromium-side controller owns the actual file I/O; this type owns
//! admission control, ordering, and progress accounting.

#![forbid(unsafe_code)]

use std::collections::{BTreeMap, VecDeque};
use std::fmt;

pub const MAX_URL_LEN: usize = 2048;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DownloadState {
    Queued,
    Active,
    Paused,
    Done,
    Failed,
}

#[derive(Debug, Clone)]
pub struct DownloadJob {
    pub id: u64,
    pub url: String,
    pub bytes_total: Option<u64>,
    pub bytes_done: u64,
    pub state: DownloadState,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum QueueError {
    UrlEmpty,
    UrlTooLong,
    QueueFull { max_pending: usize },
    NotFound,
    InvalidTransition(&'static str),
    ByteOverflow,
}

impl fmt::Display for QueueError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            QueueError::UrlEmpty => f.write_str("URL must not be empty"),
            QueueError::UrlTooLong => f.write_str("URL exceeds 2048 chars"),
            QueueError::QueueFull { max_pending } => {
                write!(f, "pending queue full (max {max_pending})")
            }
            QueueError::NotFound => f.write_str("job not found"),
            QueueError::InvalidTransition(m) => write!(f, "invalid transition: {m}"),
            QueueError::ByteOverflow => f.write_str("bytes_done exceeded bytes_total"),
        }
    }
}

impl std::error::Error for QueueError {}

#[derive(Debug)]
pub struct DownloadQueue {
    pending: VecDeque<u64>,
    jobs: BTreeMap<u64, DownloadJob>,
    max_pending: usize,
    max_active: usize,
    next_id: u64,
}

impl DownloadQueue {
    pub fn new(max_pending: usize, max_active: usize) -> Self {
        Self {
            pending: VecDeque::with_capacity(max_pending.min(1024)),
            jobs: BTreeMap::new(),
            max_pending: max_pending.max(1),
            max_active: max_active.max(1),
            next_id: 0,
        }
    }

    /// Admits a job into the pending queue. Bounded: fails instead of growing
    /// without limit (memory profile guarantee for 4 GB machines).
    pub fn enqueue(&mut self, url: &str, bytes_total: Option<u64>) -> Result<u64, QueueError> {
        if url.is_empty() {
            return Err(QueueError::UrlEmpty);
        }
        if url.chars().count() > MAX_URL_LEN {
            return Err(QueueError::UrlTooLong);
        }
        if self.pending.len() >= self.max_pending {
            return Err(QueueError::QueueFull { max_pending: self.max_pending });
        }
        let id = self.next_id;
        self.next_id += 1;
        self.pending.push_back(id);
        self.jobs.insert(
            id,
            DownloadJob { id, url: url.to_string(), bytes_total, bytes_done: 0, state: DownloadState::Queued },
        );
        Ok(id)
    }

    /// Activates queued jobs up to the concurrency cap. Returns activated ids.
    pub fn pump(&mut self) -> Vec<u64> {
        let mut activated = Vec::new();
        while self.active_count() < self.max_active {
            let Some(id) = self.pending.pop_front() else { break };
            if let Some(job) = self.jobs.get_mut(&id) {
                if job.state == DownloadState::Queued {
                    job.state = DownloadState::Active;
                    activated.push(id);
                }
            }
        }
        activated
    }

    pub fn pause(&mut self, id: u64) -> Result<(), QueueError> {
        let job = self.jobs.get_mut(&id).ok_or(QueueError::NotFound)?;
        match job.state {
            DownloadState::Active => {
                job.state = DownloadState::Paused;
                Ok(())
            }
            _ => Err(QueueError::InvalidTransition("only Active can pause")),
        }
    }

    /// Resumes a paused job: back into the pending queue (bounded admission
    /// applies) so ordering and concurrency invariants stay intact.
    pub fn resume(&mut self, id: u64) -> Result<(), QueueError> {
        if self.pending.len() >= self.max_pending {
            return Err(QueueError::QueueFull { max_pending: self.max_pending });
        }
        let job = self.jobs.get_mut(&id).ok_or(QueueError::NotFound)?;
        match job.state {
            DownloadState::Paused => {
                job.state = DownloadState::Queued;
                self.pending.push_back(id);
                Ok(())
            }
            _ => Err(QueueError::InvalidTransition("only Paused can resume")),
        }
    }

    /// Progress update. Invariant: bytes_done never exceeds bytes_total.
    pub fn progress(&mut self, id: u64, bytes_done: u64) -> Result<(), QueueError> {
        let job = self.jobs.get_mut(&id).ok_or(QueueError::NotFound)?;
        if let Some(total) = job.bytes_total {
            if bytes_done > total {
                return Err(QueueError::ByteOverflow);
            }
        }
        job.bytes_done = bytes_done;
        Ok(())
    }

    pub fn complete(&mut self, id: u64) -> Result<(), QueueError> {
        let job = self.jobs.get_mut(&id).ok_or(QueueError::NotFound)?;
        if job.state != DownloadState::Active {
            return Err(QueueError::InvalidTransition("only Active can complete"));
        }
        if let Some(total) = job.bytes_total {
            job.bytes_done = total;
        }
        job.state = DownloadState::Done;
        Ok(())
    }

    pub fn fail(&mut self, id: u64) -> Result<(), QueueError> {
        let job = self.jobs.get_mut(&id).ok_or(QueueError::NotFound)?;
        if matches!(job.state, DownloadState::Done | DownloadState::Failed) {
            return Err(QueueError::InvalidTransition("terminal state"));
        }
        if let Some(pos) = self.pending.iter().position(|&x| x == id) {
            self.pending.remove(pos);
        }
        job.state = DownloadState::Failed;
        Ok(())
    }

    pub fn job(&self, id: u64) -> Option<&DownloadJob> {
        self.jobs.get(&id)
    }

    pub fn active_count(&self) -> usize {
        self.jobs.values().filter(|j| j.state == DownloadState::Active).count()
    }

    pub fn pending_count(&self) -> usize {
        self.pending.len()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn queue() -> DownloadQueue {
        DownloadQueue::new(2, 1)
    }

    #[test]
    fn admission_is_bounded() {
        let mut q = queue();
        assert!(q.enqueue("https://a.example/f1", Some(100)).is_ok());
        assert!(q.enqueue("https://a.example/f2", Some(100)).is_ok());
        assert_eq!(
            q.enqueue("https://a.example/f3", Some(100)),
            Err(QueueError::QueueFull { max_pending: 2 })
        );
    }

    #[test]
    fn url_validation() {
        let mut q = queue();
        assert_eq!(q.enqueue("", None), Err(QueueError::UrlEmpty));
        assert_eq!(
            q.enqueue(&"https://x/".to_string() + &"a".repeat(MAX_URL_LEN), None),
            Err(QueueError::UrlTooLong)
        );
    }

    #[test]
    fn concurrency_cap_respected() {
        let mut q = DownloadQueue::new(10, 2);
        for i in 0..5 {
            q.enqueue(&format!("https://a.example/{i}"), None).unwrap();
        }
        let activated = q.pump();
        assert_eq!(activated.len(), 2);
        let again = q.pump();
        assert!(again.is_empty());
        assert_eq!(q.active_count(), 2);
        assert_eq!(q.pending_count(), 3);
    }

    #[test]
    fn pause_resume_roundtrip() {
        let mut q = queue();
        let id = q.enqueue("https://a.example/f", Some(500)).unwrap();
        assert_eq!(q.pump(), vec![id]);
        q.pause(id).unwrap();
        assert_eq!(q.job(id).unwrap().state, DownloadState::Paused);
        q.resume(id).unwrap();
        assert_eq!(q.pump(), vec![id]);
        q.progress(id, 250).unwrap();
        q.complete(id).unwrap();
        let job = q.job(id).unwrap();
        assert_eq!(job.state, DownloadState::Done);
        assert_eq!(job.bytes_done, 500);
    }

    #[test]
    fn resume_respects_pending_bound() {
        let mut q = DownloadQueue::new(2, 1);
        let a = q.enqueue("https://a.example/a", None).unwrap();
        q.enqueue("https://a.example/b", None).unwrap();
        assert_eq!(q.pump(), vec![a]); // pending now [b]
        q.enqueue("https://a.example/c", None).unwrap(); // pending [b, c] = full
        q.pause(a).unwrap();
        // Resuming the paused job must refuse: the pending bound is enforced
        // even for a legitimate resume, so admission never grows unbounded.
        assert_eq!(
            q.resume(a),
            Err(QueueError::QueueFull { max_pending: 2 })
        );
    }

    #[test]
    fn progress_never_overflows_total() {
        let mut q = queue();
        let id = q.enqueue("https://a.example/f", Some(100)).unwrap();
        assert_eq!(q.pump(), vec![id]);
        assert_eq!(q.progress(id, 101), Err(QueueError::ByteOverflow));
        assert!(q.progress(id, 100).is_ok());
    }

    #[test]
    fn failure_is_terminal_and_drains_pending_slot() {
        let mut q = queue();
        let a = q.enqueue("https://a.example/a", None).unwrap();
        let b = q.enqueue("https://a.example/b", None).unwrap();
        assert_eq!(q.pump(), vec![a]);
        assert_eq!(q.pending_count(), 1); // b waiting
        q.fail(b).unwrap(); // failure while queued drains its pending slot
        assert_eq!(q.pending_count(), 0);
        assert_eq!(q.job(b).unwrap().state, DownloadState::Failed);
        assert_eq!(q.fail(a).unwrap(), ());
        assert_eq!(q.job(a).unwrap().state, DownloadState::Failed);
        assert_eq!(
            q.fail(a),
            Err(QueueError::InvalidTransition("terminal state"))
        );
        let _ = b;
    }
}
