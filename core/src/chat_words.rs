// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 the Buuz contributors. Licensed under the Apache License,
// Version 2.0. See the LICENSE file in this crate.

//! Everyday chat words (issue #101). The word list comes from Wikipedia, so
//! words of daily talk are rare in it (өчигдөр has a count of 31) or missing
//! (уулзъя). [`crate::WordList::with_chat_words`] gives each of these words
//! at least [`CHAT_COUNT`], so word choice and autocorrect can pick them.
//! The list is hand-made from real chat typing. Keep it short and only add
//! a word when its usual misspellings do not hide another real word.

/// The smallest count that a chat word gets.
pub(crate) const CHAT_COUNT: u32 = 10_000;

pub(crate) const CHAT_WORDS: &[&str] = &[
    // Time
    "өчигдөр",
    "өнөөдөр",
    "маргааш",
    "нөгөөдөр",
    "уржигдар",
    "одоо",
    "дараа",
    "удахгүй",
    "өглөө",
    "өглөөний",
    "орой",
    "шөнө",
    "цагт",
    "есөн",
    "өвөл",
    // Questions
    "хаана",
    "хэзээ",
    "яагаад",
    "ямар",
    // Particles and short answers
    "шүү",
    "зүгээр",
    "ёстой",
    "үнэхээр",
    "гоё",
    "сайхан",
    "баярлалаа",
    "уучлаарай",
    "минь",
    // Verbs in everyday forms
    "уулзъя",
    "явъя",
    "ярья",
    "үзье",
    "идье",
    "ирье",
    "очъё",
    "болъё",
    "байя",
    "харьж",
    "харьсан",
    "ярьж",
    "ярьсан",
    "хүлээж",
    "хүлээгээрэй",
    "залгаарай",
    "бичээрэй",
    "авчраарай",
    "мэдэхгүй",
    "ойлголоо",
    "ирлээ",
    "явлаа",
    "бодоод",
    "гараад",
    "ороод",
    "ирээд",
    "очоод",
    // Things
    "гэртээ",
    "ажлаасаа",
    "бороо",
    "хүйтэн",
    "мөнгө",
    "дэлгүүр",
    "дэлгүүрээс",
    "хүүхдүүд",
    // Everyday forms that the Wikipedia list lacks: hortative -ье/-ъя,
    // past -лаа and request -ээрэй.
    "тэгье",
    "өгье",
    "авъя",
    "бодъё",
    "амарья",
    "хэлье",
    "сонсъё",
    "танилцъя",
    "амарлаа",
    "ядарлаа",
    "уулзлаа",
    "хүлээлээ",
    "хүрлээ",
    "хэллээ",
    "харагдлаа",
    "хүргээрэй",
    "өгөөрэй",
    "хийгээрэй",
    "хэлээрэй",
    "тэгээрэй",
    "сонсоорой",
    "мэдэгдээрэй",
];

/// Verb stems that take the past ending -лаа/-лээ/-лоо/-лөө (`бичлээ`,
/// `унтлаа`). Each stem is a real everyday verb. The endings follow the
/// vowel harmony of the stem, so the list holds stems, not forms.
const PAST_STEMS: &[&str] = &[
    "бич",
    "унт",
    "унш",
    "сур",
    "март",
    "хар",
    "сонс",
    "оч",
    "санагд",
    "бод",
    "үз",
    "ид",
    "ир",
    "яв",
    "ав",
    "өг",
    "гар",
    "ор",
    "гүй",
    "суу",
    "уу",
    "хүр",
    "хэл",
    "зогс",
    "тогло",
    "сана",
    "хүс",
    "мэд",
    "тус",
    "заа",
    "дуус",
    "эргэ",
    "авчир",
    "бол",
];

/// Nouns that take the reflexive comitative ending -тайгаа/-тэйгээ
/// (`найзтайгаа`, `ээжтэйгээ`: with my friend, with my mother).
const COMITATIVE_STEMS: &[&str] = &[
    "найз",
    "ээж",
    "аав",
    "ах",
    "эгч",
    "дүү",
    "хүүхэд",
    "багш",
    "охин",
    "хүү",
    "эхнэр",
    "нөхөр",
    "танил",
    "хамт олон",
    "эмээ",
];

/// The harmony class of a stem: its last vowel that is not `и`.
fn harmony(stem: &str) -> char {
    for c in stem.chars().rev() {
        match c {
            'а' | 'у' | 'я' => return 'а',
            'о' => return 'о',
            'ө' => return 'ө',
            'э' | 'ү' | 'е' => return 'э',
            _ => {}
        }
    }
    'э'
}

/// Verb stems for the endings -аад (`унтаад`) and -аарай (`унтаарай`) that
/// have a linking vowel and no past form made by rule.
const CONVERB_STEMS: &[&str] = &["ойлг", "явуул"];

/// Nouns that take the reflexive -аа (`хоолоо`: my meal) and -той (`хоолтой`).
const NOUN_STEMS: &[&str] = &["хоол", "ном", "цүнх", "машин", "найз", "ээж", "ах"];

/// The vowel pair of a harmony class: long (`аа`) and the case for `тай`.
fn long(h: char) -> &'static str {
    match h {
        'а' => "аа",
        'о' => "оо",
        'ө' => "өө",
        _ => "ээ",
    }
}

/// Forms made from the stems above. They count like the chat words.
pub(crate) fn derived_words() -> Vec<String> {
    let mut out = Vec::new();
    let consonant_final = |s: &&&str| !s.ends_with(['а', 'э', 'и', 'о', 'у', 'ү', 'ө', 'й', 'ь']);
    for stem in PAST_STEMS {
        let h = harmony(stem);
        let end = match h {
            'а' => "лаа",
            'о' => "лоо",
            'ө' => "лөө",
            _ => "лээ",
        };
        out.push(format!("{stem}{end}"));
        out.push(format!("{stem}чих{end}"));
        if consonant_final(&stem) {
            out.push(format!("{stem}{}д", long(h)));
            let imperative = match h {
                'а' => "аарай",
                'о' => "оорой",
                'ө' => "өөрэй",
                _ => "ээрэй",
            };
            out.push(format!("{stem}{imperative}"));
        }
    }
    for stem in CONVERB_STEMS {
        let h = harmony(stem);
        out.push(format!("{stem}{}д", long(h)));
        let imperative = match h {
            'а' => "аарай",
            'о' => "оорой",
            'ө' => "өөрэй",
            _ => "ээрэй",
        };
        out.push(format!("{stem}{imperative}"));
    }
    for stem in COMITATIVE_STEMS.iter().filter(|s| !s.contains(' ')) {
        let end = match harmony(stem) {
            'а' => "тайгаа",
            'о' => "тойгоо",
            'ө' => "тэйгөө",
            _ => "тэйгээ",
        };
        out.push(format!("{stem}{end}"));
    }
    for stem in NOUN_STEMS {
        let h = harmony(stem);
        out.push(format!("{stem}{}", long(h)));
        out.push(format!(
            "{stem}{}",
            match h {
                'а' => "тай",
                'о' => "той",
                'ө' => "төй",
                _ => "тэй",
            }
        ));
    }
    out
}
