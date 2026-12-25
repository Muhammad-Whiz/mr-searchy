//! Blackbox — tab sleep eligibility policy.
//!
//! Product rule (authorization, §4): **never** sleep a tab with active media,
//! important form input, uploads, downloads, or pinned state. This module is
//! the single decision point; the browser-side lifecycle controller (M3) must
//! ask it before putting any tab to sleep. Clock-skew-safe: a tab whose
//! `last_active_ms` is in the future (synced clock jump) is treated as active.

#![forbid(unsafe_code)]

/// Hard protections that veto sleep regardless of idle time.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Protection {
    /// Media is playing or recording.
    MediaPlayback,
    /// The user has uncommitted form input on this tab.
    FormInput,
    /// An upload is in flight (e.g. file picker POST, WebRTC send).
    ActiveUpload,
    /// A download is in flight from this tab.
    ActiveDownload,
    /// User pinned the tab.
    Pinned,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TabActivity {
    pub media: bool,
    pub form_input: bool,
    pub uploading: bool,
    pub downloading: bool,
    pub pinned: bool,
    /// Last user interaction with this tab (focus, input, navigation).
    pub last_active_ms: u64,
}

impl TabActivity {
    pub fn is_protected(&self) -> bool {
        self.media
            || self.form_input
            || self.uploading
            || self.downloading
            || self.pinned
    }

    pub fn protections(&self) -> Vec<Protection> {
        let mut v = Vec::new();
        if self.media {
            v.push(Protection::MediaPlayback);
        }
        if self.form_input {
            v.push(Protection::FormInput);
        }
        if self.uploading {
            v.push(Protection::ActiveUpload);
        }
        if self.downloading {
            v.push(Protection::ActiveDownload);
        }
        if self.pinned {
            v.push(Protection::Pinned);
        }
        v
    }
}

/// Decides whether a tab may be put to sleep.
///
/// Eligible iff: no hard protection is active AND the tab has been idle for at
/// least `idle_threshold_ms`. A future-dated `last_active_ms` (clock jump)
/// counts as active — `saturating_sub` yields 0, below any threshold.
pub fn eligible_for_sleep(activity: &TabActivity, now_ms: u64, idle_threshold_ms: u64) -> bool {
    if activity.is_protected() {
        return false;
    }
    let idle = now_ms.saturating_sub(activity.last_active_ms);
    idle >= idle_threshold_ms
}

/// Suggests the next wake-up check timestamp for a tab that is currently not
/// eligible, so the lifecycle controller can schedule without polling hot.
/// Returns `None` for protected tabs (they must not be scheduled at all).
pub fn next_check_ms(activity: &TabActivity, now_ms: u64, idle_threshold_ms: u64) -> Option<u64> {
    if activity.is_protected() {
        return None;
    }
    let idle = now_ms.saturating_sub(activity.last_active_ms);
    let remaining = idle_threshold_ms.saturating_sub(idle);
    Some(now_ms + remaining.max(1))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn active_tab() -> TabActivity {
        TabActivity {
            media: false,
            form_input: false,
            uploading: false,
            downloading: false,
            pinned: false,
            last_active_ms: 0,
        }
    }

    #[test]
    fn idle_unprotected_tab_sleeps() {
        let t = active_tab();
        assert!(eligible_for_sleep(&t, 100_000, 60_000));
    }

    #[test]
    fn every_hard_protection_vetoes_sleep() {
        let variants = [
            (Protection::MediaPlayback, TabActivity { media: true, ..active_tab() }),
            (Protection::FormInput, TabActivity { form_input: true, ..active_tab() }),
            (Protection::ActiveUpload, TabActivity { uploading: true, ..active_tab() }),
            (Protection::ActiveDownload, TabActivity { downloading: true, ..active_tab() }),
            (Protection::Pinned, TabActivity { pinned: true, ..active_tab() }),
        ];
        for (prot, tab) in variants {
            assert!(
                !eligible_for_sleep(&tab, 1_000_000, 1_000),
                "{prot:?} must veto sleep"
            );
            assert!(tab.protections().contains(&prot));
        }
    }

    #[test]
    fn below_threshold_is_active() {
        let t = TabActivity { last_active_ms: 59_999, ..active_tab() };
        assert!(!eligible_for_sleep(&t, 60_000, 60_000));
        let boundary = TabActivity { last_active_ms: 0, ..active_tab() };
        assert!(eligible_for_sleep(&boundary, 60_000, 60_000));
    }

    #[test]
    fn clock_skew_is_safe() {
        let t = TabActivity { last_active_ms: 999_999, ..active_tab() };
        assert!(!eligible_for_sleep(&t, 1_000, 1_000));
        assert_eq!(next_check_ms(&t, 1_000, 60_000), Some(61_000));
    }

    #[test]
    fn protected_tabs_never_scheduled() {
        let t = TabActivity { media: true, ..active_tab() };
        assert_eq!(next_check_ms(&t, 0, 1_000), None);
    }
}
