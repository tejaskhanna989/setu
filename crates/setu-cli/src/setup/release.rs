//! The Setu version a stick was made or last updated with, which its record
//! keeps (`Record::release`) so messages can say older or newer. Records
//! written before 0.4 name none: such a stick is older than any setu that
//! reads this. `update::version_id` stays the setu.efi integrity hash.
use super::{Environment, Record};
use anyhow::Result;
use std::cmp::Ordering;

/// This setu's version.
pub(super) const CURRENT: &str = env!("CARGO_PKG_VERSION");

/// `a` against `b`, by their numeric dot-separated parts; a pre-release
/// suffix (`0.4.0-rc.1`) is left out.
pub(super) fn compare(a: &str, b: &str) -> Ordering {
    let parts = |version: &str| -> Vec<u64> {
        version
            .split(['-', '+'])
            .next()
            .unwrap_or_default()
            .split('.')
            .map(|part| part.parse().unwrap_or(0))
            .collect()
    };
    let (a, b) = (parts(a), parts(b));
    let length = a.len().max(b.len());
    let pad = |mut v: Vec<u64>| {
        v.resize(length, 0);
        v
    };
    pad(a).cmp(&pad(b))
}

/// The version of a stick made by a newer setu than this one.
pub(super) fn newer(record: &Record) -> Option<String> {
    record
        .release
        .clone()
        .filter(|version| compare(version, CURRENT) == Ordering::Greater)
}

/// Whether a stick was made by an older setu than this one.
pub(super) fn older(record: &Record) -> bool {
    record
        .release
        .as_deref()
        .is_none_or(|version| compare(version, CURRENT) == Ordering::Less)
}

/// Before this older setu changes `record`'s stick (`doing`, such as "put
/// the older Setu on it"): ask on a terminal, accept with `--yes`, and
/// refuse otherwise, changing nothing.
pub(super) fn allow_older(
    environment: &Environment<'_>,
    record: &Record,
    yes: bool,
    doing: &str,
) -> Result<()> {
    let Some(theirs) = newer(record) else {
        return Ok(());
    };
    super::consent(
        environment,
        yes,
        &format!(
            "This stick has Setu {theirs}, newer than this setu ({CURRENT}). {}?",
            capitalized(doing)
        ),
        &format!(
            "this stick has Setu {theirs}, newer than this setu ({CURRENT}): use setu \
             {theirs} or newer"
        ),
    )
}

fn capitalized(text: &str) -> String {
    let mut chars = text.chars();
    chars
        .next()
        .map(|first| first.to_uppercase().chain(chars).collect())
        .unwrap_or_default()
}

/// `setu status`'s line for `record`'s Setu version.
pub(super) fn describe(record: &Record) -> String {
    match &record.release {
        Some(version) => match compare(version, CURRENT) {
            Ordering::Equal => version.clone(),
            Ordering::Less => format!("{version}; this setu is {CURRENT}"),
            Ordering::Greater => format!("{version}, newer than this setu ({CURRENT})"),
        },
        None => format!("Setu 0.3 or older; this setu is {CURRENT}"),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn versions_compare_by_their_numbers() {
        assert_eq!(compare("0.3.0", "0.4.0"), Ordering::Less);
        assert_eq!(compare("0.10.0", "0.9.9"), Ordering::Greater);
        assert_eq!(compare("1.0", "1.0.0"), Ordering::Equal);
        assert_eq!(compare("0.4.0-rc.1", "0.4.0"), Ordering::Equal);
    }
}
