import { defineConfig } from "tsdown";

// One entry per language, so "verbalis/core" plus "verbalis/<code>" bundles only that language
const LANGUAGES = {
  ar: "arabic",
  cs: "czech",
  da: "danish",
  de: "german",
  el: "greek",
  en: "english",
  es: "spanish",
  fi: "finnish",
  fr: "french",
  hi: "hindi",
  hu: "hungarian",
  id: "indonesian",
  is: "icelandic",
  it: "italian",
  ja: "japanese",
  ko: "korean",
  nb: "norwegian",
  nl: "dutch",
  pl: "polish",
  pt: "portuguese",
  ro: "romanian",
  sk: "slovak",
  sv: "swedish",
  tr: "turkish",
  zh: "mandarin",
};

export default defineConfig({
  entry: {
    index: "src/index.ts",
    core: "src/core.ts",
    ...Object.fromEntries(Object.entries(LANGUAGES).map(([code, name]) => [code, `src/languages/${code}/${name}.ts`])),
  },
  format: "esm",
  dts: true,
  platform: "neutral",
});
