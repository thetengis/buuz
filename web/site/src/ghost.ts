// SPDX-License-Identifier: MIT OR Apache-2.0
// Example phrases for the typewriter placeholder of each typing language. They are
// Latin text: the page converts them with the scheme of the page, so the example
// result always matches the rule that is on. Languages other than Mongolian,
// English and Russian are drafts for a native speaker to check.

const OTHER: Record<string, string[]> = {
  ru: ["privet, mir", "kak dela?", "spasibo bolshoe", "dobroe utro", "ya lyublyu buuz", "do svidaniya"],
  uk: ["pryvit, svite", "yak spravy?", "dyakuyu", "dobryi den", "do pobachennya", "ya lyublyu buuz"],
  be: ["pryvitanne", "dziakuj", "dobry dzien", "jak spravy?", "da pabachennia"],
  bg: ["zdravey, svyat", "kak si?", "blagodarya", "dobro utro", "do skoro"],
  sr: ["zdravo, svete", "hvala", "dobar dan", "kako si?", "prijatelj"],
  mk: ["zdravo, svete", "blagodaram", "dobar den", "kako si?", "prijatel"],
  kk: ["saelem, jaqsy", "rahmet", "qosh keldiniz", "qalaysyn?"],
  ky: ["salam, jakshy", "rahmat", "kandaysyn?", "kosh keliniz"],
};

/** The language of a scheme id: "ru-gost" is Russian, "mn-mns" is Mongolian. */
export const schemeLanguage = (scheme: string): string => scheme.split("-")[0];

/** The example phrases for a scheme, or null when the Mongolian ones apply. */
export function ghostPhrases(scheme: string): string[] | null {
  return OTHER[schemeLanguage(scheme)] ?? null;
}

/** The phrases in random order. */
export function shuffled(list: string[]): string[] {
  const out = [...list];
  for (let i = out.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [out[i], out[j]] = [out[j], out[i]];
  }
  return out;
}

// Tsagaan Sar (lunar new year) greetings. The date moves each year, so the
// table lists each year's first day. Add the next year before it comes.
const TSAGAAN_SAR: Record<number, string> = { 2027: "2027-02-07" };
const TSAGAAN_SAR_PHRASES = ["amar baina uu", "saihan shinelj baina uu", "sar shinedee saihan shineleerei", "tsagaan sariin mend"];
const DAY = 86_400_000;

/** The holiday phrases for `now`: Tsagaan Sar greetings from 14 days before the day to 4 days after. */
export function seasonalPhrases(now: Date): string[] {
  const first = TSAGAAN_SAR[now.getFullYear()];
  if (!first) return [];
  const [y, m, d] = first.split("-").map(Number);
  const days = (now.getTime() - new Date(y, m - 1, d).getTime()) / DAY;
  return days >= -14 && days < 5 ? TSAGAAN_SAR_PHRASES : [];
}

/** The pool with the holiday phrases first, in random order, when there is a holiday. */
export function withSeason(pool: string[], now: Date): string[] {
  const extra = shuffled(seasonalPhrases(now));
  return extra.length ? [...extra, ...pool] : pool;
}
