#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_ar_test) {
  ASSERT_EQUALS(U"في عام ألفين وأربعة وعشرين قتل ثلاثة أشخاص وخمسة عشر جريحا خلال سبع ساعات.",
                verbalize("ar", U"في عام ٢٠٢٤ قتل 3 أشخاص و15 جريحا خلال 7 ساعات."));
  ASSERT_EQUALS(U"بلغ اثنان فاصلة خمسة مليون دولار وواحد وخمسون مليون ريال وثلاثة عشر ألف شخص ومئتان وخمسون ألفا.",
                verbalize("ar", U"بلغ 2.5 مليون دولار و51 مليون ريال و13 ألف شخص و250 ألف.", only(&Options::numbers)));
  ASSERT_EQUALS(U"عند الساعة الرابعة عشرة والنصف وصل اثنان وعشرون شخصا، وفي الساعة التاسعة وخمس دقائق غادروا.",
                verbalize("ar", U"عند الساعة 14:30 وصل 22 شخصا، وفي 9:05 غادروا.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"الخامس عشر من مايو عام ألفين وأربعة وعشرين وألف وأربعمائة وخمسة وأربعين هجري وألفين واثنين وعشرين "
      U"ميلادي",
      verbalize("ar", U"15/5/2024 و1445 هـ و2022م", only(&Options::numbers)));
  ASSERT_EQUALS(U"كأس العالم (الحادي والعشرين من نوفمبر إلى الثامن عشر من ديسمبر)",
                verbalize("ar", U"كأس العالم (21/11-18/12)", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"سعره خمسة دولارات وخمسون سنتا أو عشرون دولارا، بنسبة أربعين في المائة وثلاثون درجة مئوية ومن عشرة "
      U"إلى خمسة عشر كيلومترا",
      verbalize("ar", U"سعره $5.50 أو 20 دولارا، بنسبة 40% و30°C و10-15 كم", only(&Options::numbers)));
  ASSERT_EQUALS(U"فاز الفريق اثنان مقابل واحد بين ألفين واثني عشر وألفين وستة عشر",
                verbalize("ar", U"فاز الفريق 2-1 بين 2012-2016", only(&Options::numbers)));
  ASSERT_EQUALS(U"الخمسة والعشرون عاما وبـعشرين كيلومترا و واحد فاصلة ثمانية مليون",
                verbalize("ar", U"الـ25 عاما وبـ20 كلم و8ر1 مليون", only(&Options::numbers)));
  ASSERT_EQUALS(U"في أواخر الخمسينيات وخلال ثمانينيات القرن الثامن عشر",
                verbalize("ar", U"في أواخر 1950s وخلال 1780s", only(&Options::numbers)));
  ASSERT_EQUALS(U"بأكثر من خمسمائة مليون دولار وستة وعشرون فاصلة خمسة مليون دولار",
                verbalize("ar", U"بأكثر من 500$ مليون و26.5$ مليون دولار", only(&Options::numbers)));
  ASSERT_EQUALS(U"إذا كان A أكبر من B و س أصغر من ص فإن ص ناقص واحد أو (اثنان ص ناقص واحد) موجب",
                verbalize("ar", U"إذا كان A > B و س < ص فإن ص-1 أو (2 ص -1) موجب"));
  ASSERT_EQUALS(U"ISBN واحد شرطة ثمانية خمسة اثنان ثلاثة ثلاثة شرطة صفر تسعة تسعة شرطة ستة",
                verbalize("ar", U"ISBN 1-85233-099-6"));
  ASSERT_EQUALS(
      U"حوالي أربعة آلاف وخمسمائة قبل الميلاد وفي العصر (من ثمانية آلاف وخمسمائة إلى أربعة آلاف وخمسمائة قبل "
      U"الميلاد)",
      verbalize("ar", U"حوالي 4500ق. وفي العصر (8500-4500 ق. م)"));
  ASSERT_EQUALS(U"يومه الأربعاء الثالث، وولد في (من ألفين واثنين إلى ) وفي السادس والعشرين من ايار",
                verbalize("ar", U"يومه الأربعاء 3، وولد في (2002- ) وفي 26 ايار"));
  ASSERT_EQUALS(
      U"يمثل سالب عشرة فاصلة أربعة بالمائة وميل النجم سالب تسعين درجة لا كوفيد تسعة عشر وضغط سبعون مليمتر زئبق",
      verbalize("ar", U"يمثل -10,4 بالمائة وميل النجم -90° لا كوفيد -19 وضغط 70 mm Hg"));
  ASSERT_EQUALS(U"ولايات نزوى (سبع)، وبهلا (خمس)، وإزكي(خمس) والأهداف الرابعة والخامسة والرابعة عشرة",
                verbalize("ar", U"ولايات نزوى (7)، وبهلا (5)، وإزكي(5) والأهداف 4 و5 و14"));
  ASSERT_EQUALS(
      U"في أواخر القرن التاسع عشر، البالغ من عشرة إلى عشرين مليون دولار وفي غضون ما بين مئتين وخمسين "
      U"وثلاثمائة وخمسين عاما وجرى ستون- مئتان- ثمانمائة متر",
      verbalize("ar", U"في أواخر 1800s، البالغ 10- 20 مليون دولار وفي غضون 250- 350 عاما وجرى 60- 200- 800 متر",
                only(&Options::numbers)));
  ASSERT_EQUALS(U"العامل الخامس والعاملين الحادي عشر والثالث عشر وعشرة أس ستة",
                verbalize("ar", U"العامل V والعاملين XI وXIII و10^6"));
  ASSERT_EQUALS(U"في ثلاثينيات القرن التاسع عشر و أربعينيات القرن التاسع عشر وخمسينيات القرن التاسع عشر",
                verbalize("ar", U"في 1830sو 1840s و1850s"));
  ASSERT_EQUALS(U"من أربعمائة إلى ستمائة مليون دولار وسبعمائة مليون دولار ومائة وخمسون مليون دولار ألفين",
                verbalize("ar", U"400-600 $ مليون دولار و700 $ مليون و150 مليون $ 2000"));
  ASSERT_EQUALS(U"عند ثمانون درجة مئوية بالموسم الثاني فالحلقة الخامسة بالمرتبة الثالثة",
                verbalize("ar", U"عند 80° م بالموسم 2 فالحلقة 5 بالمرتبة 3"));
  ASSERT_EQUALS(U"(الأعلام) (الجزء الأول صفحة مائة وخمسة وعشرون) وصوت البرلمان اثنين وعشرين مقابل خمسة عشر",
                verbalize("ar", U"(الأعلام) (1/125) وصوت البرلمان 22-15"));
  ASSERT_EQUALS(U"MHC-اثنان وMHC الثاني وDSM-IV-TR", verbalize("ar", U"MHC-II وMHC II وDSM-IV-TR"));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_ar_review_test) {
  ASSERT_EQUALS(U"من ألفين وخمسة إلى ألفين وستة", verbalize("ar", U"من 2005-06"));
  ASSERT_EQUALS(U"درجة الحرارة سالب خمس درجات مئوية.", verbalize("ar", U"درجة الحرارة -5 °C."));
  ASSERT_EQUALS(U"الكيلومتر الواحد", verbalize("ar", U"الـ1 كم"));
  return true;
}

// A range of clock times starts at its first time, not at the minutes beside the hyphen
REGISTER_TEST(numbers_ar_time_range_test) {
  ASSERT_EQUALS(U"مفتوح الساعة الثامنة إلى الساعة السادسة عشرة والنصف.", verbalize("ar", U"مفتوح 8:00-16:30."));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: الثالث والعشرين من سبتمبر, ثلثان.", verbalize("ar", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node عشرون نقطة أحد عشر, الإصدار اثنان نقطة أربعة, v اثنان نقطة أربعة نقطة واحد.",
                verbalize("ar", U"Node 20.11, الإصدار 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_ar_symbol_test) {
  // ≥ and ≤ before a value
  ASSERT_EQUALS(U"x أكبر من أو يساوي خمسة", verbalize("ar", U"x ≥ 5"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_ar_code_test) {
  ASSERT_EQUALS(U"CS, ألفان وستة وعشرون, صفر ثمانية واحد ثلاثة", verbalize("ar", U"CS-2026-0813"));
  ASSERT_EQUALS(U"ألفين وستة وعشرين, مائة وثمانية عشر, أربعة آلاف وأربعمائة وتسعة", verbalize("ar", U"2026-118-4409"));
  ASSERT_EQUALS(U"رقم ألفين وستة وعشرين, سبعة وسبعون", verbalize("ar", U"رقم 2026-77"));
  ASSERT_EQUALS(U"من عشرة إلى خمسة عشر", verbalize("ar", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_ar_duration_test) {
  ASSERT_EQUALS(U"مدة المقطع ثلاث دقائق خمس عشرة ثانية.", verbalize("ar", U"مدة المقطع 3:15."));
  ASSERT_EQUALS(U"استمر الاجتماع حتى الساعة الثالثة عشرة.", verbalize("ar", U"استمر الاجتماع حتى الساعة 13:00."));
  ASSERT_EQUALS(U"استمرت المكالمة دقيقة واحدة اثنتان وأربعون ثانية.", verbalize("ar", U"استمرت المكالمة 1:42."));
  ASSERT_EQUALS(U"مدة التسجيل ثماني وأربعون دقيقة اثنتا عشرة ثانية.", verbalize("ar", U"مدة التسجيل 48:12."));
  ASSERT_EQUALS(U"الساعة الواحدة واثنتان وأربعون دقيقة", verbalize("ar", U"الساعة 1:42"));
  return true;
}

// A minus between numbers is a subtraction
REGISTER_TEST(numbers_ar_reverb_pass_test) {
  ASSERT_EQUALS(U"كتب الطالب سبعة ناقص ثلاثة يساوي أربعة على السبورة.",
                verbalize("ar", U"كتب الطالب 7 − 3 = 4 على السبورة."));
  return true;
}

} // namespace verbalis::test
