// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 the Buuz contributors. Licensed under the Apache License,
// Version 2.0.

//! Mongolian Cyrillic to Latin (issue #176), for names, forms, URLs and
//! user names. Two styles:
//!
//! - [`LatinStyle::Casual`]: plain ASCII as people write Mongolian in chat
//!   (ө and ү as `o` and `u`, х as `h`). Buuz types most of it back.
//! - [`LatinStyle::Mns5217`]: the national standard MNS 5217:2012, used on
//!   passports (ө `ö`, ү `ü`, х `kh`). The `mn-mns` scheme reads it back.
//!
//! Characters without a row (Latin, digits, punctuation, other scripts) stay
//! as they are.

/// A Latin style for [`romanize`].
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum LatinStyle {
    /// Everyday ASCII Latin, as in chat.
    Casual,
    /// MNS 5217:2012, the official standard.
    Mns5217,
}

impl LatinStyle {
    /// Every style, in the order a picker shows them.
    pub const ALL: [LatinStyle; 2] = [LatinStyle::Casual, LatinStyle::Mns5217];

    /// The stable id: `casual` or `mns`.
    pub fn id(self) -> &'static str {
        match self {
            LatinStyle::Casual => "casual",
            LatinStyle::Mns5217 => "mns",
        }
    }

    /// The style with this id, if any.
    pub fn from_id(id: &str) -> Option<LatinStyle> {
        LatinStyle::ALL.into_iter().find(|s| s.id() == id)
    }
}

/// The Latin for one lower-case Cyrillic letter, or `None` when the letter
/// has no row.
fn latin(c: char, style: LatinStyle) -> Option<&'static str> {
    let casual = style == LatinStyle::Casual;
    Some(match c {
        'а' => "a",
        'б' => "b",
        'в' => "v",
        'г' => "g",
        'д' => "d",
        'е' => "ye",
        'ё' => "yo",
        'ж' => "j",
        'з' => "z",
        'и' | 'й' | 'ъ' | 'ь' => "i",
        'к' => "k",
        'л' => "l",
        'м' => "m",
        'н' => "n",
        'о' => "o",
        'ө' if casual => "o",
        'ө' => "ö",
        'п' => "p",
        'р' => "r",
        'с' => "s",
        'т' => "t",
        'у' => "u",
        'ү' if casual => "u",
        'ү' => "ü",
        'ф' => "f",
        'х' if casual => "h",
        'х' => "kh",
        'ц' => "ts",
        'ч' => "ch",
        'ш' | 'щ' => "sh",
        'ы' => "y",
        'э' => "e",
        'ю' => "yu",
        'я' => "ya",
        _ => return None,
    })
}

/// Write Mongolian Cyrillic `text` in Latin letters with `style`.
///
/// A capital letter gives a capital first letter (`Х` is `Kh`). In a word
/// written in capitals, the whole Latin is in capitals (`ХААН` is `KHAAN`).
pub fn romanize(text: &str, style: LatinStyle) -> String {
    let chars: Vec<char> = text.chars().collect();
    let mut out = String::with_capacity(text.len() + text.len() / 4);
    for (i, &c) in chars.iter().enumerate() {
        let lower = c.to_lowercase().next().unwrap_or(c);
        let Some(to) = latin(lower, style) else {
            out.push(c);
            continue;
        };
        if !c.is_uppercase() {
            out.push_str(to);
            continue;
        }
        let next_upper = chars.get(i + 1).is_some_and(|n| n.is_uppercase());
        let next_letter = chars.get(i + 1).is_some_and(|n| n.is_alphabetic());
        let prev_upper = i > 0 && chars[i - 1].is_uppercase();
        if next_upper || (prev_upper && !next_letter) {
            out.extend(to.chars().flat_map(char::to_uppercase));
        } else {
            let mut it = to.chars();
            if let Some(first) = it.next() {
                out.extend(first.to_uppercase());
            }
            out.extend(it);
        }
    }
    out
}
