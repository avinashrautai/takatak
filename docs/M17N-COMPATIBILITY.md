# Marathi typewriter compatibility audit

Upstream: m17n-db REL-1-8-13, MIM/mr-krutidev.mim, blob 37a52312df28cf4e0d5511e643815644ed78a06b. Author: Aniruddha Purushottamrao Mohod. Copyright (c) 2006-2007 Red Hat, Inc. LGPL-2.1-or-later. See THIRD-PARTY.md.

Compared 854 unique printable key/output pairs from the upstream declarative mapping (duplicate identical entries removed; keypad symbols handled separately). This compares committed Unicode strings, not font shaping, rendering, or actual m17n runtime behavior/precedence. Build 35: 795 exact, 59 differences. This candidate: 816 exact, 38 differences. All 816 matching pairs are checked as independent source-derived regression fixtures in tests/m17n_compat_cases.hpp.

Fixed: independent ऊ (mq) and ऐ (,s), legacy झ/त्र completion and vowel/reph combinations, and alternate धी sequence /kkh. Existing mw and ,S aliases remain. Generic conjunct formation with ~ is separate from listed pairs. No m17n runtime is bundled.

## Remaining differences

11 are intentional or provisional keymap choices (modern punctuation, visarga via a~, ङ/द्व, ध्य/द्य, रू via jw, ऱ्). 23 have upstream ZWJ in one-position reph or incomplete/cluster sequences; our engine uses canonical cluster input without forcing a joiner. The other four are ambiguous/conflicting or suspect upstream rules: [kW and HkW (legacy खॉ and भॉ; ours खॅ and भॅ; use [kkW and HkkW for the long forms), fGk (upstream भि but G is ळ), and >ks (upstream decomposed/odd vowel sequence; ours झे, >kks for झो). No claim of complete upstream equivalence. Do not blindly copy legacy errors or override agreed modern keymap.

Exact remaining pairs (key, source text, current text):
```text
"@"	/	@
"#"	₹	#
"$"	ऱ्	₹
"*"	×	*
"}"	द्व	ङ
"|"	द्य	ध्य
":"	रू	ऱ्
"Z"	र्‍	र्
"|k"	द्या	ध्या
"[kW"	खॉ	खॅ
"HkW"	भॉ	भॅ
"fGk"	भि	ळिा
"ez%"	म्रः	म्र:
"R;%"	त्यः	त्य:
"fX"	ग्‍ि	ग्ि
"f?"	घ्‍ि	घ्ि
"f{"	क्ष्‍ि	क्ष्ि
"fD"	क्‍ि	क्ि
"fF"	थ्‍ि	थ्ि
"fH"	भ्‍ि	भ्ि
"fL"	स्‍ि	स्ि
"fR"	त्‍ि	त्ि
"f'"	श्‍ि	श्ि
"f\""	ष्‍ि	ष्ि
"f["	ख्‍ि	ख्ि
"f."	ण्‍ि	ण्ि
"f/"	ध्‍ि	ध्ि
"f}"	द्वि	ङि
"fE"	म्‍ि	म्ि
"fT"	ज्‍ि	ज्ि
"fY"	ल्‍ि	ल्ि
"fU"	न्‍ि	न्ि
"fI"	प्‍ि	प्ि
"fO"	व्‍ि	व्ि
"fP"	च्‍ि	च्ि
"fC"	ब्‍ि	ब्ि
"Drha"	क्‍तीं	क्तीं
">ks"	झाे	झे
```

The fixture subset intentionally excludes unresolved differences. Reaudit when final keymap choices are approved.
