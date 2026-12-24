// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 the Buuz contributors. Licensed under the Apache License,
// Version 2.0.

//! Real chat typing from the maintainer: shortcuts and the short particle `u`.
//! Each case is a word that the maintainer typed for an everyday sentence.

use std::sync::Arc;

use buuz_core::{convert_with, Options, WordList};

const REAL: &str = include_str!("../../data/wordlist/mn.txt");

/// The web defaults: smart mode with the word list.
fn web() -> Options {
    Options {
        words: Some(Arc::new(WordList::parse(REAL).unwrap().with_chat_words())),
        ..Options::smart()
    }
}

fn eq(input: &str, want: &str) {
    assert_eq!(convert_with(input, &web()), want, "input {input:?}");
}

#[test]
fn chat_shortcuts_expand() {
    eq("snu yu bn?", "сайн уу юу байна?");
    eq("sainu yu bn ", "сайн уу юу байна ");
    eq("ih huiten bna, ", "их хүйтэн байна, ");
    eq("mar heden ", "маргааш хэдэн ");
    eq("bodood uzi ", "бодоод үзье ");
    eq("daraa yri ", "дараа ярья ");
    eq("huleej baiy ", "хүлээж байя ");
    eq("mungu baihgui shde ", "мөнгө байхгүй ш дээ ");
}

#[test]
fn shortcut_case_follows_the_keys() {
    eq("Snu ", "Сайн уу ");
    eq("Yu ", "Юу ");
}

#[test]
fn a_short_particle_u_is_doubled_after_a_word() {
    eq("boloh u?", "болох уу?");
    eq("uusan u?", "уусан уу?");
    eq("uzsen u ", "үзсэн үү ");
    eq("Boloh U?", "Болох Уу?");
}

#[test]
fn a_lone_u_without_a_word_before_stays() {
    eq("u", "у");
    eq("u ", "у ");
}

#[test]
fn classic_mode_is_unchanged() {
    assert_eq!(
        convert_with("boloh u? snu ", &Options::classic()),
        "болох у? сну "
    );
}

#[test]
fn a_short_final_long_vowel_is_chosen_from_the_list() {
    eq("boro orson ", "бороо орсон ");
    eq("bi odo gerte ", "би одоо гэртээ ");
    eq("dara ", "дараа ");
    eq("ajlaasa garaad ", "ажлаасаа гараад ");
}

#[test]
fn a_listed_word_with_a_short_final_vowel_stays() {
    eq("shine ", "шинэ ");
    eq("ene ", "энэ ");
}

#[test]
fn a_merged_past_and_particle_split() {
    eq("boroo orsnu?", "бороо орсон уу?");
    eq("irsnu ", "ирсэн үү ");
    eq("uzsnu ", "үзсэн үү ");
    eq("bolsnuu ", "болсон уу ");
}

#[test]
fn a_merged_sh_dee_splits() {
    eq("mungu baihguishde ", "мөнгө байхгүй ш дээ ");
    eq("medehguishdee ", "мэдэхгүй ш дээ ");
}

#[test]
fn a_merged_dee_splits_after_a_chat_word() {
    eq("zugerdee ", "зүгээр дээ ");
    eq("zugeerdee ", "зүгээр дээ ");
    eq("Bainadaa ", "Байна даа ");
}

#[test]
fn a_case_ending_is_not_split() {
    // -даа/-дээ is also the dative with a reflexive ending.
    eq("ajildaa ", "ажилдаа ");
}

#[test]
fn everyday_words_win_with_the_chat_list() {
    eq("uchigdur ", "өчигдөр ");
    eq("bi odo gerte harij bn ", "би одоо гэртээ харьж байна ");
    eq("eej mini ", "ээж минь ");
    eq("kino baisan shuu ", "кино байсан шүү ");
    eq("medehgui ee bodod ", "мэдэхгүй ээ бодоод ");
}

#[test]
fn y_and_final_ya_forms_are_chosen() {
    eq("yusun tsagt uulziy, ", "есөн цагт уулзъя, ");
    eq("ystoi goy kino ", "ёстой гоё кино ");
    eq("ugluunii tsai ", "өглөөний цай ");
}

#[test]
fn the_chat_words_need_the_call() {
    let plain = Options {
        words: Some(Arc::new(WordList::parse(REAL).unwrap())),
        ..Options::smart()
    };
    assert_eq!(convert_with("uchigdur ", &plain), "учигдур ");
}

#[test]
fn a_soft_ending_before_ye_and_ya_is_a_sign() {
    eq("tegiye ", "тэгье ");
    eq("ugiye ", "өгье ");
    eq("amariya ", "амарья ");
    eq("aviya ", "авъя ");
    eq("bodiyo ", "бодъё ");
}

#[test]
fn everyday_past_forms_and_requests() {
    eq("amarla ", "амарлаа ");
    eq("yadarla ", "ядарлаа ");
    eq("uulzla ", "уулзлаа ");
    eq("hurle ", "хүрлээ ");
    eq("haragdla ", "харагдлаа ");
    eq("hurgerei ", "хүргээрэй ");
    eq("ugurei ", "өгөөрэй ");
    eq("hiigerei ", "хийгээрэй ");
    eq("helerei ", "хэлээрэй ");
}

#[test]
fn a_missing_long_vowel_in_the_middle_and_at_the_end() {
    eq("hulele ", "хүлээлээ ");
    eq("bugdere ", "бүгдээрээ ");
    eq("gantsara ", "ганцаараа ");
}

#[test]
fn a_typed_ya_after_a_consonant_may_need_a_sign() {
    eq("uulzya ", "уулзъя ");
    eq("yarya ", "ярья ");
    eq("avya ", "авъя ");
}

#[test]
fn past_forms_of_everyday_verbs() {
    eq("bichle ", "бичлээ ");
    eq("untla ", "унтлаа ");
    eq("martla ", "мартлаа ");
    eq("sonslo ", "сонслоо ");
    eq("ochlo ", "очлоо ");
    eq("harla ", "харлаа ");
    eq("unshla ", "уншлаа ");
    eq("guile ", "гүйлээ ");
}

#[test]
fn with_my_friend_and_my_mother() {
    eq("naiztaiga ", "найзтайгаа ");
    eq("ejteige ", "ээжтэйгээ ");
    eq("avtaiga ", "аавтайгаа ");
    eq("huhedteige ", "хүүхэдтэйгээ ");
}

#[test]
fn more_forms_of_everyday_verbs() {
    eq("garchihla ", "гарчихлаа ");
    eq("idchihle ", "идчихлээ ");
    eq("irerei ", "ирээрэй ");
    eq("boloroi ", "болоорой ");
    eq("avchirad ", "авчираад ");
    eq("oilgod ", "ойлгоод ");
    eq("yavuulad ", "явуулаад ");
}

#[test]
fn my_own_things() {
    eq("holoo ", "хоолоо ");
    eq("holtoi ", "хоолтой ");
    eq("naizaa ", "найзаа ");
}

#[test]
fn two_long_vowels_typed_short_in_one_word() {
    eq("yavulad ", "явуулаад ");
}
