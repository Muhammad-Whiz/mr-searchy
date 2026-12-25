//! Blackbox — workspace domain model.
//!
//! Workspaces are the top-level organizational unit: each owns its tabs,
//! session state and appearance. This crate is the pure domain core; persistence
//! and IPC live in the Chromium-side bridge behind `kWorkspaceServiceBridge`.

#![forbid(unsafe_code)]

pub mod lifecycle;

use std::fmt;

/// Hard limit chosen to keep snapshot/restore O(n) work trivial even on the
/// 4 GB hardware profile (see docs/05-performance/performance-plan.md).
pub const MAX_WORKSPACES: usize = 1_000;
pub const MAX_NAME_LEN: usize = 64;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Workspace {
    pub id: u64,
    pub name: String,
    pub created_at_ms: u64,
    pub tab_count: usize,
    pub pinned: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum WorkspaceError {
    NameEmpty,
    NameTooLong,
    NameDuplicate,
    WorkspaceLimit,
    NotFound,
    LastWorkspace,
    ActiveWorkspace,
}

impl fmt::Display for WorkspaceError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let msg = match self {
            WorkspaceError::NameEmpty => "workspace name must not be empty",
            WorkspaceError::NameTooLong => "workspace name exceeds 64 chars",
            WorkspaceError::NameDuplicate => "a workspace with this name exists",
            WorkspaceError::WorkspaceLimit => "workspace limit (1000) reached",
            WorkspaceError::NotFound => "workspace not found",
            WorkspaceError::LastWorkspace => "cannot remove the last workspace",
            WorkspaceError::ActiveWorkspace => "cannot remove the active workspace",
        };
        f.write_str(msg)
    }
}

impl std::error::Error for WorkspaceError {}

#[derive(Debug, Default)]
pub struct WorkspaceManager {
    workspaces: Vec<Workspace>,
    active_id: Option<u64>,
    next_id: u64,
}

impl WorkspaceManager {
    pub fn new() -> Self {
        Self::default()
    }

    /// Creates a workspace. Names are unique, non-empty, <= 64 chars.
    pub fn create_workspace(&mut self, name: &str, now_ms: u64) -> Result<u64, WorkspaceError> {
        if name.trim().is_empty() {
            return Err(WorkspaceError::NameEmpty);
        }
        if name.chars().count() > MAX_NAME_LEN {
            return Err(WorkspaceError::NameTooLong);
        }
        if self.workspaces.iter().any(|w| w.name == name) {
            return Err(WorkspaceError::NameDuplicate);
        }
        if self.workspaces.len() >= MAX_WORKSPACES {
            return Err(WorkspaceError::WorkspaceLimit);
        }
        let id = self.next_id;
        self.next_id += 1;
        self.workspaces.push(Workspace {
            id,
            name: name.to_string(),
            created_at_ms: now_ms,
            tab_count: 0,
            pinned: false,
        });
        if self.active_id.is_none() {
            self.active_id = Some(id);
        }
        Ok(id)
    }

    pub fn switch_to(&mut self, id: u64) -> Result<(), WorkspaceError> {
        if !self.workspaces.iter().any(|w| w.id == id) {
            return Err(WorkspaceError::NotFound);
        }
        self.active_id = Some(id);
        Ok(())
    }

    /// Removes a workspace. The active workspace and the last workspace are
    /// protected — callers must switch away first. This keeps "instant
    /// switching + snapshot restore" invariant: there is always a live target.
    pub fn remove_workspace(&mut self, id: u64) -> Result<(), WorkspaceError> {
        if self.workspaces.len() <= 1 {
            return Err(WorkspaceError::LastWorkspace);
        }
        if self.active_id == Some(id) {
            return Err(WorkspaceError::ActiveWorkspace);
        }
        let before = self.workspaces.len();
        self.workspaces.retain(|w| w.id != id);
        if self.workspaces.len() == before {
            return Err(WorkspaceError::NotFound);
        }
        Ok(())
    }

    pub fn set_tab_count(&mut self, id: u64, count: usize) -> Result<(), WorkspaceError> {
        let ws = self
            .workspaces
            .iter_mut()
            .find(|w| w.id == id)
            .ok_or(WorkspaceError::NotFound)?;
        ws.tab_count = count;
        Ok(())
    }

    pub fn active(&self) -> Option<&Workspace> {
        self.active_id
            .and_then(|id| self.workspaces.iter().find(|w| w.id == id))
    }

    /// Snapshot ordered by creation time (stable for UI restore).
    pub fn snapshot(&self) -> Vec<&Workspace> {
        let mut v: Vec<&Workspace> = self.workspaces.iter().collect();
        v.sort_by_key(|w| (w.created_at_ms, w.id));
        v
    }

    pub fn len(&self) -> usize {
        self.workspaces.len()
    }

    pub fn is_empty(&self) -> bool {
        self.workspaces.is_empty()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn create_and_activate_first() {
        let mut m = WorkspaceManager::new();
        let id = m.create_workspace("Research", 100).unwrap();
        assert_eq!(m.active().map(|w| w.id), Some(id));
        assert_eq!(m.len(), 1);
    }

    #[test]
    fn rejects_bad_names() {
        let mut m = WorkspaceManager::new();
        assert_eq!(m.create_workspace("   ", 1), Err(WorkspaceError::NameEmpty));
        assert_eq!(
            m.create_workspace(&"x".repeat(65), 1),
            Err(WorkspaceError::NameTooLong)
        );
        let ok_len = "y".repeat(64);
        assert!(m.create_workspace(&ok_len, 1).is_ok());
    }

    #[test]
    fn rejects_duplicates() {
        let mut m = WorkspaceManager::new();
        m.create_workspace("Work", 1).unwrap();
        assert_eq!(m.create_workspace("Work", 2), Err(WorkspaceError::NameDuplicate));
    }

    #[test]
    fn switch_and_snapshot_order() {
        let mut m = WorkspaceManager::new();
        let a = m.create_workspace("A", 10).unwrap();
        let b = m.create_workspace("B", 20).unwrap();
        m.create_workspace("C", 5).unwrap();
        m.switch_to(b).unwrap();
        assert_eq!(m.active().map(|w| w.name.as_str()), Some("B"));
        let names: Vec<&str> = m.snapshot().iter().map(|w| w.name.as_str()).collect();
        assert_eq!(names, vec!["C", "A", "B"]); // creation-time order
        assert_eq!(m.switch_to(9999), Err(WorkspaceError::NotFound));
        let _ = a;
    }

    #[test]
    fn removal_guards() {
        let mut m = WorkspaceManager::new();
        let a = m.create_workspace("A", 1).unwrap();
        let b = m.create_workspace("B", 2).unwrap();
        // Active workspace is A (first created): removing the non-active
        // workspace B succeeds.
        m.remove_workspace(b).unwrap();
        // Back to two workspaces with A active: removing the ACTIVE one is
        // refused; the non-active one can go.
        m.switch_to(a).unwrap();
        let c = m.create_workspace("C", 3).unwrap();
        assert_eq!(m.remove_workspace(a), Err(WorkspaceError::ActiveWorkspace));
        m.remove_workspace(c).unwrap();
        // A alone: the last workspace can never be removed.
        assert_eq!(m.remove_workspace(a), Err(WorkspaceError::LastWorkspace));
    }

    #[test]
    fn workspace_limit_enforced() {
        let mut m = WorkspaceManager::new();
        for i in 0..MAX_WORKSPACES {
            m.create_workspace(&format!("w{i}"), i as u64).unwrap();
        }
        assert_eq!(
            m.create_workspace("overflow", 0),
            Err(WorkspaceError::WorkspaceLimit)
        );
    }
}
