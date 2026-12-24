// SPDX-License-Identifier: MIT OR Apache-2.0

//! Update check helper. The settings apps fetch the latest GitHub release and
//! pass the JSON here. This code does no input or output: it only reads text.
//! The input method never calls it.

/// Parse `1.2.3` or `v1.2.3` into up to four numbers. A suffix such as
/// `-beta.1` or `+build` gives `None`: a pre-release is never offered.
pub fn parse_version(s: &str) -> Option<[u32; 4]> {
    let s = s.trim();
    let s = s
        .strip_prefix('v')
        .or_else(|| s.strip_prefix('V'))
        .unwrap_or(s);
    let mut out = [0u32; 4];
    let mut count = 0;
    for part in s.split('.') {
        if count == 4 || part.is_empty() || !part.bytes().all(|b| b.is_ascii_digit()) {
            return None;
        }
        out[count] = part.parse().ok()?;
        count += 1;
    }
    (count > 0).then_some(out)
}

/// The string value of `"key"` in a flat scan of the JSON text. Escapes are
/// not supported: a tag with a backslash gives `None`.
fn string_value<'a>(json: &'a str, key: &str) -> Option<&'a str> {
    let needle = format!("\"{key}\"");
    let at = json.find(&needle)? + needle.len();
    let rest = json[at..].trim_start().strip_prefix(':')?.trim_start();
    let rest = rest.strip_prefix('"')?;
    let end = rest.find('"')?;
    let value = &rest[..end];
    (!value.contains('\\')).then_some(value)
}

/// True when `"key": true` appears in the JSON text.
fn flag_true(json: &str, key: &str) -> bool {
    let needle = format!("\"{key}\"");
    json.find(&needle)
        .map(|at| {
            json[at + needle.len()..]
                .trim_start()
                .strip_prefix(':')
                .map(|r| r.trim_start().starts_with("true"))
                .unwrap_or(false)
        })
        .unwrap_or(false)
}

/// The tag of the release in `json` when it is newer than `current`.
/// A draft, a pre-release, a bad tag or an older tag gives `None`.
pub fn newer_tag<'a>(json: &'a str, current: &str) -> Option<&'a str> {
    if flag_true(json, "draft") || flag_true(json, "prerelease") {
        return None;
    }
    let tag = string_value(json, "tag_name")?;
    let latest = parse_version(tag)?;
    let now = parse_version(current)?;
    (latest > now).then_some(tag)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_versions() {
        assert_eq!(parse_version("2.0.1"), Some([2, 0, 1, 0]));
        assert_eq!(parse_version("v2.10"), Some([2, 10, 0, 0]));
        assert_eq!(parse_version("2.0.0-beta.1"), None);
        assert_eq!(parse_version("1.2.3.4.5"), None);
        assert_eq!(parse_version(""), None);
        assert_eq!(parse_version("v"), None);
    }

    #[test]
    fn compares_by_number_not_text() {
        let json = r#"{"tag_name": "v2.10.0", "draft": false}"#;
        assert_eq!(newer_tag(json, "2.9.0"), Some("v2.10.0"));
        assert_eq!(newer_tag(json, "2.10.0"), None);
        assert_eq!(newer_tag(json, "3.0.0"), None);
    }

    #[test]
    fn skips_drafts_prereleases_and_junk() {
        assert_eq!(
            newer_tag(r#"{"tag_name":"v9.0.0","draft":true}"#, "2.0.0"),
            None
        );
        assert_eq!(
            newer_tag(r#"{"tag_name":"v9.0.0","prerelease": true}"#, "2.0.0"),
            None
        );
        assert_eq!(newer_tag(r#"{"tag_name":"nightly"}"#, "2.0.0"), None);
        assert_eq!(newer_tag(r#"{"message":"Not Found"}"#, "2.0.0"), None);
        assert_eq!(newer_tag("not json", "2.0.0"), None);
        assert_eq!(newer_tag(r#"{"tag_name":"v3.0.0"}"#, "bad"), None);
    }
}
