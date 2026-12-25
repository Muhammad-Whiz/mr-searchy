//! Blackbox — blackbox-net-accel.
//!
//! Predictive connection warm-up policy for slow and high-latency networks:
//! scores candidate destinations from usage history and omnibox input, then
//! emits a *budget-capped plan* of preconnects and DNS prefetches. This
//! service owns no sockets — the browser process executes the plan through
//! the net stack; this crate is the isolated, auditable policy core
//! (authorization §2: Rust where isolation/reliability/perf genuinely benefit).
//!
//! Invariants (mirrored by the C++ unit tests, enforced here too):
//! * HTTPS origins only; loopback/private/.local origins are never planned;
//! * plans never exceed the budget (preconnects + DNS prefetched);
//! * output is deterministic: same input => same plan, byte-for-byte;
//! * zero unsafe code, explicit caps on everything.

#![forbid(unsafe_code)]

use std::collections::HashMap;

/// Recency half-life for the exponential decay, in days.
const RECENCY_HALF_LIFE_DAYS: f64 = 7.0;
/// Score weights (sum to 1.0), then a navigation-intent multiplier when the
/// typed prefix matches: what the user is typing RIGHT NOW dominates ambient
/// history warmth.
const W_FREQUENCY: f64 = 0.5;
const W_RECENCY: f64 = 0.3;
const W_PREFIX: f64 = 0.2;
const INTENT_BOOST: f64 = 3.0;
/// 14-day relevance window, in milliseconds.
const RECENCY_WINDOW_MS: i64 = 14 * 24 * 60 * 60 * 1000;

/// Budget caps for one plan.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Budget {
    pub max_preconnects: usize,
    pub max_dns_prefetches: usize,
}

impl Default for Budget {
    fn default() -> Self {
        Budget { max_preconnects: 3, max_dns_prefetches: 8 }
    }
}

/// One learned destination.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DestinationRecord {
    /// "https://example.com" — normalized to origin form.
    pub origin: String,
    pub visits: u32,
    /// Monotonic milliseconds of the last navigation commit.
    pub last_visit_ms: i64,
}

/// What the browser should do with the origin.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Action {
    /// Warm TCP(+TLS) for the origin.
    Preconnect,
    /// Resolve DNS only.
    DnsPrefetch,
}

/// One entry of a plan.
#[derive(Debug, Clone, PartialEq)]
pub struct PlanItem {
    pub origin: String,
    pub action: Action,
    pub score: f64,
}

/// A complete, budget-capped, ordered plan.
#[derive(Debug, Clone, PartialEq)]
pub struct Plan {
    pub items: Vec<PlanItem>,
}

/// True when the origin must never be touched by speculation. HTTPS-only,
/// no loopback, no private ranges (IPv4 heuristics), no `.local`.
pub fn origin_is_speculation_safe(origin: &str) -> bool {
    let Some(rest) = origin.strip_prefix("https://") else {
        return false; // non-HTTPS or missing scheme: never
    };
    let host_port = rest
        .split(['/', '?', '#'])
        .next()
        .unwrap_or("");
    let host = host_port
        .rsplit_once(':')
        .map(|(h, _)| h)
        .unwrap_or(host_port)
        .to_ascii_lowercase();
    let host = host.trim_end_matches('.');
    if host.is_empty() {
        return false;
    }
    if host == "localhost" || host.ends_with(".localhost") || host.ends_with(".local") {
        return false;
    }
    !private_ipv4(host)
}

/// IPv4 private/loopback/link-local detection for dotted-quad literals.
fn private_ipv4(host: &str) -> bool {
    let octets: Vec<&str> = host.split('.').collect();
    if octets.len() != 4 {
        return false;
    }
    let nums: Option<Vec<u8>> = octets
        .iter()
        .map(|o| o.parse::<u8>().ok())
        .collect();
    let Some(nums) = nums else { return false };
    let [a, b, _, _] = [nums[0], nums[1], nums[2], nums[3]];
    match a {
        127 | 10 | 0 => true,
        169 => b == 254,
        192 => b == 168,
        172 => (16..=31).contains(&b),
        _ => false,
    }
}

fn prefix_score(origin: &str, prefix: &str) -> f64 {
    if prefix.is_empty() {
        return 0.0;
    }
    let lower_origin = origin.to_ascii_lowercase();
    let lower_prefix = prefix.to_ascii_lowercase();
    if let Some(_) = lower_origin.find(&lower_prefix) {
        let ratio = lower_prefix.len() as f64 / lower_origin.len().max(1) as f64;
        0.5 + 0.5 * (1.0_f64).min(ratio * 8.0)
    } else {
        0.0
    }
}

/// Build the plan for `typed_prefix` over `records` at monotonic time `now_ms`.
/// Deterministic: ties break by origin, ascending.
pub fn build_plan(
    typed_prefix: &str,
    records: &[DestinationRecord],
    budget: Budget,
    now_ms: i64,
) -> Plan {
    // 1. normalize + merge by origin.
    let mut merged: HashMap<String, DestinationRecord> = HashMap::new();
    for r in records {
        if !origin_is_speculation_safe(&r.origin) {
            continue;
        }
        // Normalize to origin: scheme://host[:port]/ with trailing slash.
        let normalized = normalize_origin(&r.origin);
        let entry = merged
            .entry(normalized.clone())
            .or_insert_with(|| DestinationRecord {
                origin: normalized,
                visits: 0,
                last_visit_ms: 0,
            });
        entry.visits += r.visits;
        entry.last_visit_ms = entry.last_visit_ms.max(r.last_visit_ms);
    }

    let max_visits = merged.values().map(|r| r.visits).max().unwrap_or(1);
    let max_visits = max_visits.max(1);

    // 2. score + window filter.
    let mut scored: Vec<PlanItem> = merged
        .values()
        .filter(|r| now_ms - r.last_visit_ms <= RECENCY_WINDOW_MS)
        .map(|r| {
            let freq = r.visits as f64 / max_visits as f64;
            let age_days =
                ((now_ms - r.last_visit_ms).max(0) as f64) / (24.0 * 60.0 * 60.0 * 1000.0);
            let recency = 0.5_f64.powf(age_days / RECENCY_HALF_LIFE_DAYS);
            let prefix = prefix_score(&r.origin, typed_prefix);
            let mut score = W_FREQUENCY * freq + W_RECENCY * recency + W_PREFIX * prefix;
            if prefix > 0.0 {
                score *= INTENT_BOOST;
            }
            PlanItem { origin: r.origin.clone(), action: Action::Preconnect, score }
        })
        .filter(|item| item.score > 0.0)
        .collect();

    scored.sort_by(|a, b| {
        b.score
            .partial_cmp(&a.score)
            .unwrap_or(std::cmp::Ordering::Equal)
            .then_with(|| a.origin.cmp(&b.origin))
    });

    // 3. budget: first N preconnect, next M as DNS-only.
    let mut items = Vec::new();
    for (i, mut item) in scored.into_iter().enumerate() {
        if i < budget.max_preconnects {
            item.action = Action::Preconnect;
        } else if i < budget.max_preconnects + budget.max_dns_prefetches {
            item.action = Action::DnsPrefetch;
        } else {
            break;
        }
        items.push(item);
    }
    Plan { items }
}

/// Record a committed navigation (recency + visits update). Pure.
pub fn record_visit(record: &DestinationRecord, now_ms: i64) -> DestinationRecord {
    DestinationRecord {
        origin: record.origin.clone(),
        visits: record.visits.saturating_add(1),
        last_visit_ms: now_ms,
    }
}

fn normalize_origin(origin: &str) -> String {
    // Origin form: scheme://authority/ — strip path/query/fragment.
    let rest = origin
        .split_once("://")
        .map(|(_, r)| r)
        .unwrap_or(origin);
    let authority = rest
        .split(['/', '?', '#'])
        .next()
        .unwrap_or("");
    let authority = authority.to_ascii_lowercase();
    format!("https://{authority}/")
}


/// ------------------------------------------------------------- quality
///
/// Coarse connection-quality buckets from Network Quality Estimator-style
/// inputs. PARITY NOTE: the C++ implementation in
/// chromium_integration/blackbox/browser/blackbox_net_accelerator.{h,cc} is the
/// source of truth for these constants; keep them in sync (both sides are
/// unit-tested against the same thresholds).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Quality {
    /// No valid measurements — behave as fast (under-warming costs latency,
    /// over-warming on fast links costs little).
    Unknown,
    Fast,
    Constrained,
    Slow,
}

/// Classification thresholds:
///   fast        = sub-250 ms RTT AND >= 2 Mbps
///   constrained = sub-800 ms RTT AND >= 150 kbps
///   slow        = anything worse on either axis
pub fn classify_quality(rtt_ms: i64, downlink_kbps: i32) -> Quality {
    if rtt_ms <= 0 || downlink_kbps <= 0 {
        return Quality::Unknown;
    }
    if rtt_ms <= 250 && downlink_kbps >= 2000 {
        Quality::Fast
    } else if rtt_ms <= 800 && downlink_kbps >= 150 {
        Quality::Constrained
    } else {
        Quality::Slow
    }
}

/// Quality-scaled politeness budget: fewer warmed targets on slow links,
/// where speculation itself is the scarce resource.
pub fn budget_for_quality(quality: Quality) -> Budget {
    match quality {
        Quality::Fast | Quality::Unknown => Budget { max_preconnects: 3, max_dns_prefetches: 8 },
        Quality::Constrained => Budget { max_preconnects: 2, max_dns_prefetches: 6 },
        Quality::Slow => Budget { max_preconnects: 1, max_dns_prefetches: 4 },
    }
}

/// Resource-class deferral advice for the net layer (policy only — the
/// browser process applies it; this crate never touches sockets).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DeferAdvice {
    None,
    DeferImages,
    DeferHeavyMedia,
}

pub fn defer_advice_for_quality(quality: Quality) -> DeferAdvice {
    match quality {
        Quality::Fast | Quality::Unknown => DeferAdvice::None,
        Quality::Constrained => DeferAdvice::DeferImages,
        Quality::Slow => DeferAdvice::DeferHeavyMedia,
    }
}

/// Best known destination by frequency x recency (no prefix term — the
/// intent plan has no keystrokes yet). Mirrors the C++ TopKnownOrigin.
fn top_known_origin(records: &[DestinationRecord], now_ms: i64) -> Option<String> {
    let mut best: Option<(f64, String)> = None;
    for r in records {
        if !origin_is_speculation_safe(&r.origin) {
            continue;
        }
        let age_ms = (now_ms - r.last_visit_ms).max(0);
        let age_days = age_ms as f64 / (24.0 * 60.0 * 60.0 * 1000.0);
        let recency = 0.5_f64.powf(age_days / RECENCY_HALF_LIFE_DAYS);
        let freq = (r.visits as f64 / 10.0).min(1.0);
        let score = W_FREQUENCY * freq + W_RECENCY * recency;
        if best.as_ref().map(|(s, _)| score > *s).unwrap_or(true) {
            best = Some((score, normalize_origin(&r.origin)));
        }
    }
    best.map(|(_, origin)| origin)
}

/// Search-intent warm plan — the "slow search engine becomes faster" path,
/// honestly stated: nothing makes the ENGINE itself faster; what changes is
/// WHEN its handshake happens. Composed in strict priority order:
///   1. engine origin preconnect (near-certain destination),
///   2. highlighted suggestion preconnect (explicit intent),
///   3. best known destination preconnect while slots remain,
///   4. DNS for intent targets that did not fit the preconnect slots
///      (preconnected origins are skipped — DNS is implied).
pub fn search_intent_plan(
    engine_origin: &str,
    highlighted_origin: &str,
    records: &[DestinationRecord],
    quality: Quality,
    now_ms: i64,
) -> Plan {
    let budget = budget_for_quality(quality);
    let mut items: Vec<PlanItem> = Vec::new();

    let mut push_preconnect = |origin: &str, items: &mut Vec<PlanItem>| {
        if !origin_is_speculation_safe(origin) || items.len() >= budget.max_preconnects {
            return;
        }
        let normalized = normalize_origin(origin);
        if items.iter().any(|i| i.origin == normalized) {
            return; // dedupe
        }
        let score = 1.0 - items.len() as f64 * 0.1;
        items.push(PlanItem { origin: normalized, action: Action::Preconnect, score });
    };

    push_preconnect(engine_origin, &mut items);
    push_preconnect(highlighted_origin, &mut items);
    let top = top_known_origin(records, now_ms);
    if let Some(ref origin) = top {
        push_preconnect(origin, &mut items);
    }

    // DNS for intent targets that did not fit the preconnect slots.
    let mut push_dns = |origin: &str, items: &mut Vec<PlanItem>| {
        if !origin_is_speculation_safe(origin) {
            return;
        }
        let normalized = normalize_origin(origin);
        if items.iter().any(|i| i.origin == normalized) {
            return; // preconnect implies DNS
        }
        if items.len() >= budget.max_preconnects + budget.max_dns_prefetches {
            return;
        }
        let score = 0.5 - items.len() as f64 * 0.05;
        items.push(PlanItem { origin: normalized, action: Action::DnsPrefetch, score });
    };
    push_dns(highlighted_origin, &mut items);
    if let Some(ref origin) = top {
        push_dns(origin, &mut items);
    }

    Plan { items }
}

#[cfg(test)]
mod tests {

    use super::*;

    const NOW: i64 = 1_000_000_000_000;
    const DAY: i64 = 24 * 60 * 60 * 1000;

    fn rec(origin: &str, visits: u32, days_ago: i64) -> DestinationRecord {
        DestinationRecord { origin: origin.into(), visits, last_visit_ms: NOW - days_ago * DAY }
    }

    #[test]
    fn https_only_and_no_private_origins() {
        for safe in ["https://example.com/", "https://example.com:8443/"] {
            assert!(origin_is_speculation_safe(safe), "{safe} must be safe");
        }
        for bad in [
            "http://example.com/",
            "https://localhost/",
            "https://127.0.0.1/",
            "https://10.0.0.5/",
            "https://192.168.1.1/",
            "https://172.16.0.1/",
            "https://172.31.9.9/",
            "https://169.254.1.1/",
            "https://printer.local/",
            "https://foo.localhost/",
            "file:///tmp/x",
            "chrome://settings/",
            "",
        ] {
            assert!(!origin_is_speculation_safe(bad), "{bad} must be unsafe");
        }
        // 172.32+ is public.
        assert!(origin_is_speculation_safe("https://172.32.0.1/"));
    }

    #[test]
    fn budget_caps_plan() {
        let budget = Budget { max_preconnects: 2, max_dns_prefetches: 3 };
        let records = vec![
            rec("https://a.com/", 10, 0),
            rec("https://b.com/", 9, 0),
            rec("https://c.com/", 8, 0),
            rec("https://d.com/", 7, 0),
            rec("https://e.com/", 6, 0),
            rec("https://f.com/", 5, 0),
        ];
        let plan = build_plan("", &records, budget, NOW);
        let pre = plan.items.iter().filter(|i| i.action == Action::Preconnect).count();
        let dns = plan.items.iter().filter(|i| i.action == Action::DnsPrefetch).count();
        assert_eq!(pre, 2);
        assert_eq!(dns, 3);
        assert_eq!(plan.items.len(), 5);
    }

    #[test]
    fn prefix_hit_ranks_above_ambient_warmth() {
        let records = vec![
            rec("https://github.com/", 1, 0),
            rec("https://en.wikipedia.org/", 10, 5),
        ];
        let plan = build_plan("git", &records, Budget::default(), NOW);
        assert_eq!(plan.items[0].origin, "https://github.com/");
    }

    #[test]
    fn recency_window_drops_cold_sites() {
        let records = vec![rec("https://very-old.example/", 5, 20)];
        let plan = build_plan("", &records, Budget::default(), NOW);
        assert!(plan.items.is_empty());
    }

    #[test]
    fn deterministic_tiebreak_by_origin() {
        let records = vec![
            rec("https://zeta.com/", 5, 0),
            rec("https://alpha.com/", 5, 0),
        ];
        let a = build_plan("", &records, Budget::default(), NOW);
        let b = build_plan("", &records, Budget::default(), NOW);
        assert_eq!(a, b);
        assert_eq!(a.items[0].origin, "https://alpha.com/");
    }

    #[test]
    fn dedupes_and_merges_by_origin() {
        let records = vec![rec("https://example.com/", 3, 0), rec("https://example.com/", 2, 1)];
        let plan = build_plan("", &records, Budget::default(), NOW);
        let count = plan.items.iter().filter(|i| i.origin == "https://example.com/").count();
        assert_eq!(count, 1);
    }

    #[test]
    fn record_visit_updates() {
        let r = rec("https://example.com/", 2, 0);
        let updated = record_visit(&r, NOW);
        assert_eq!(updated.visits, 3);
        assert_eq!(updated.last_visit_ms, NOW);
    }

    #[test]
    fn normalizes_paths_queries_fragments() {
        let records = vec![rec("https://EXAMPLE.com/some/page?q=1#frag", 1, 0)];
        let plan = build_plan("", &records, Budget::default(), NOW);
        assert_eq!(plan.items[0].origin, "https://example.com/");
    }

    #[test]
    fn empty_input_gives_empty_plan() {
        let plan = build_plan("", &[], Budget::default(), NOW);
        assert!(plan.items.is_empty());
    }

    #[test]
    fn unsafe_origins_never_enter_plan_even_if_smuggled() {
        let records = vec![rec("http://insecure.example/", 100, 0), rec("https://192.168.0.9/", 99, 0)];
        let plan = build_plan("", &records, Budget::default(), NOW);
        assert!(plan.items.is_empty());
    }

    // ------------------------------------------------------- quality tests

    #[test]
    fn quality_classification_boundaries() {
        assert_eq!(classify_quality(50, 50_000), Quality::Fast);
        assert_eq!(classify_quality(250, 2_000), Quality::Fast);
        assert_eq!(classify_quality(251, 100_000), Quality::Constrained);
        assert_eq!(classify_quality(800, 150), Quality::Constrained);
        assert_eq!(classify_quality(801, 100_000), Quality::Slow);
        assert_eq!(classify_quality(100, 149), Quality::Slow);
        assert_eq!(classify_quality(0, 0), Quality::Unknown);
        assert_eq!(classify_quality(-5, 1_000), Quality::Unknown);
    }

    #[test]
    fn budget_shrinks_monotonically_with_quality() {
        let fast = budget_for_quality(Quality::Fast);
        let constrained = budget_for_quality(Quality::Constrained);
        let slow = budget_for_quality(Quality::Slow);
        let unknown = budget_for_quality(Quality::Unknown);
        assert!(slow.max_preconnects <= constrained.max_preconnects);
        assert!(constrained.max_preconnects <= fast.max_preconnects);
        assert!(slow.max_dns_prefetches <= constrained.max_dns_prefetches);
        assert!(constrained.max_dns_prefetches <= fast.max_dns_prefetches);
        assert_eq!(unknown.max_preconnects, fast.max_preconnects);
        assert_eq!(slow.max_preconnects, 1);
    }

    #[test]
    fn defer_advice_escalates_on_slow_links() {
        assert_eq!(defer_advice_for_quality(Quality::Fast), DeferAdvice::None);
        assert_eq!(defer_advice_for_quality(Quality::Unknown), DeferAdvice::None);
        assert_eq!(defer_advice_for_quality(Quality::Constrained), DeferAdvice::DeferImages);
        assert_eq!(defer_advice_for_quality(Quality::Slow), DeferAdvice::DeferHeavyMedia);
    }

    // ------------------------------------------------ search-intent tests

    #[test]
    fn engine_origin_is_always_the_first_warm_target() {
        let plan = search_intent_plan("https://www.google.com/", "", &[], Quality::Slow, NOW);
        assert_eq!(plan.items.len(), 1);
        assert_eq!(plan.items[0].origin, "https://www.google.com/");
        assert_eq!(plan.items[0].action, Action::Preconnect);
    }

    #[test]
    fn highlighted_origin_wins_second_slot_when_budget_allows() {
        let plan = search_intent_plan(
            "https://www.google.com/",
            "https://github.com/openai",
            &[],
            Quality::Fast,
            NOW,
        );
        assert_eq!(plan.items.len(), 2);
        assert_eq!(plan.items[0].origin, "https://www.google.com/");
        assert_eq!(plan.items[1].origin, "https://github.com/");
    }

    #[test]
    fn slow_budget_keeps_only_the_engine_preconnect() {
        let plan = search_intent_plan(
            "https://www.google.com/",
            "https://github.com/openai",
            &[],
            Quality::Slow,
            NOW,
        );
        assert_eq!(plan.items.len(), 2);
        assert_eq!(plan.items[0].origin, "https://www.google.com/");
        assert_eq!(plan.items[0].action, Action::Preconnect);
        assert_eq!(plan.items[1].origin, "https://github.com/");
        assert_eq!(plan.items[1].action, Action::DnsPrefetch);
    }

    #[test]
    fn highlighted_private_origin_is_never_warmed() {
        let plan = search_intent_plan(
            "https://www.google.com/",
            "https://192.168.1.40/radius",
            &[],
            Quality::Fast,
            NOW,
        );
        assert!(!plan
            .items
            .iter()
            .any(|i| i.origin == "https://192.168.1.40/"));
        assert_eq!(plan.items[0].origin, "https://www.google.com/");
    }

    #[test]
    fn highlighted_duplicate_of_engine_is_merged() {
        let plan = search_intent_plan(
            "https://www.google.com/",
            "https://www.google.com/",
            &[],
            Quality::Fast,
            NOW,
        );
        assert_eq!(plan.items.len(), 1);
    }

    #[test]
    fn known_destination_fills_third_slot_and_dns_skips_preconnected() {
        let records = vec![rec("https://news.ycombinator.com/", 9, 1)];
        let plan = search_intent_plan(
            "https://www.google.com/",
            "https://github.com/openai",
            &records,
            Quality::Fast,
            NOW,
        );
        assert_eq!(plan.items.len(), 3);
        assert_eq!(plan.items[2].origin, "https://news.ycombinator.com/");
        assert_eq!(plan.items[2].action, Action::Preconnect);
    }
}
