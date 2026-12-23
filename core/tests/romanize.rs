// SPDX-License-Identifier: Apache-2.0
//! Mongolian Cyrillic to Latin (issue #176).

use buuz_core::{romanize, LatinStyle, Scheme};

fn check(style: LatinStyle, cases: &[(&str, &str)]) {
    for (input, want) in cases {
        assert_eq!(romanize(input, style), *want, "{} on {input:?}", style.id());
    }
}

#[test]
fn ids_round_trip() {
    for s in LatinStyle::ALL {
        assert_eq!(LatinStyle::from_id(s.id()), Some(s));
    }
    assert_eq!(LatinStyle::from_id("nope"), None);
}

#[test]
fn casual_is_plain_ascii() {
    check(
        LatinStyle::Casual,
        &[
            ("сайн байна уу", "sain baina uu"),
            ("өнөөдөр", "onoodor"),
            ("үнээ", "unee"),
            ("хүн", "hun"),
            ("цагаан", "tsagaan"),
            ("чихэр", "chiher"),
            ("шар", "shar"),
            ("жаргал", "jargal"),
            ("ёс", "yos"),
            ("ес", "yes"),
            ("юу", "yuu"),
            ("ямар", "yamar"),
            ("аавын", "aavyn"),
            ("морь", "mori"),
            ("Улаанбаатар", "Ulaanbaatar"),
        ],
    );
    let all = "абвгдеёжзийклмноөпрстуүфхцчшщъыьэюя";
    assert!(romanize(all, LatinStyle::Casual).is_ascii());
}

#[test]
fn mns_follows_the_standard() {
    check(
        LatinStyle::Mns5217,
        &[
            ("Хүрэлсүх", "Khürelsükh"),
            ("Өлзий", "Ölzii"),
            ("Цэцэг", "Tsetseg"),
            ("Чингис", "Chingis"),
            ("Ерөөл", "Yerööl"),
            ("Жаргалсайхан", "Jargalsaikhan"),
            ("Оюун-Эрдэнэ", "Oyuun-Erdene"),
            ("аавын", "aavyn"),
        ],
    );
}

#[test]
fn capitals() {
    check(
        LatinStyle::Mns5217,
        &[
            ("ХААН БАНК", "KHAAN BANK"),
            ("Хаан", "Khaan"),
            ("ЦЭЦЭГ", "TSETSEG"),
            ("Ч", "Ch"),
            ("ЧБ", "CHB"),
        ],
    );
}

#[test]
fn other_text_passes_through() {
    check(
        LatinStyle::Casual,
        &[
            ("buuz 2.0 — бууз!", "buuz 2.0 — buuz!"),
            ("", ""),
            ("😀 ok\nшинэ", "😀 ok\nshine"),
        ],
    );
}

/// The official style read back with the `mn-mns` scheme gives the same
/// Cyrillic, for words without the letters the standard merges
/// (и/й/ъ/ь as `i`, ш/щ as `sh`).
#[test]
fn mns_round_trips_through_the_mns_scheme() {
    let list = include_str!("../../data/wordlist/mn.txt");
    let mut checked = 0;
    let mut bad = Vec::new();
    for word in list.lines().filter(|l| !l.starts_with('#')) {
        let word = word.split('\t').next().unwrap_or("").trim();
        if word.is_empty() || word.contains(['й', 'ъ', 'ь', 'щ']) {
            continue;
        }
        checked += 1;
        let back = Scheme::MongolianMns.convert(&romanize(word, LatinStyle::Mns5217));
        if back != word {
            bad.push(word.to_string());
        }
    }
    assert!(checked > 1000, "only {checked} words checked");
    // `тс`/`кх`/`сх`/`цх` read back as ц/х, and `ые`… as `ye`. Allow a few.
    let share = bad.len() as f64 / checked as f64;
    assert!(
        share < 0.01,
        "{} of {checked} differ: {:?}",
        bad.len(),
        &bad[..bad.len().min(20)]
    );
}

/// Casual Latin typed back into Buuz (smart mode with the word list) gives
/// the same Cyrillic for most common words. ө/ү come back from the word
/// list, so this is a share, not every word.
#[test]
fn casual_types_back_with_buuz() {
    use buuz_core::{convert_with, Options, WordList};
    use std::sync::Arc;
    let list = include_str!("../../data/wordlist/mn.txt");
    let words = Arc::new(WordList::parse(list).expect("word list parses"));
    let opts = Options {
        words: Some(words),
        ..Options::smart()
    };
    let mut checked = 0;
    let mut bad = Vec::new();
    for word in list.lines().filter(|l| !l.starts_with('#')).take(2000) {
        let word = word.split('\t').next().unwrap_or("").trim();
        if word.is_empty() || word.contains(['ъ', 'ь', 'щ']) {
            continue;
        }
        checked += 1;
        let typed = format!("{} ", romanize(word, LatinStyle::Casual));
        let back = convert_with(&typed, &opts);
        if back.trim_end() != word {
            bad.push(format!("{word}:{}", back.trim_end()));
        }
    }
    let share = 1.0 - bad.len() as f64 / checked as f64;
    assert!(share > 0.95, "round trip {share:.3}");
}
