// Copyright (c) 2024 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/ui/color/brave_ref_color_mixer.h"

#include "ui/color/color_provider.h"
#include "ui/color/color_recipe.h"
#include "ui/color/dynamic_color/palette_factory.h"

namespace ui {
namespace {

void AddBaseline(ColorProvider* provider) {
  auto& mixer = provider->AddMixer();

  // Baseline primitive palette from @brave/leo tokens (styles.json). These feed
  // nala::kColorPrimitive* via ui::kColorRef* in nala_color_mixer.cc.
  mixer[kColorRefNeutral0] = {SkColorSetRGB(0x00, 0x00, 0x00)};
  mixer[kColorRefNeutral4] = {SkColorSetRGB(0x0f, 0x0f, 0x0f)};
  mixer[kColorRefNeutral5] = {SkColorSetRGB(0x14, 0x14, 0x15)};
  mixer[kColorRefNeutral6] = {SkColorSetRGB(0x14, 0x14, 0x14)};
  mixer[kColorRefNeutral8] = {SkColorSetRGB(0x18, 0x18, 0x19)};
  mixer[kColorRefNeutral10] = {SkColorSetRGB(0x1c, 0x1c, 0x1d)};
  mixer[kColorRefNeutral12] = {SkColorSetRGB(0x1f, 0x1f, 0x23)};
  mixer[kColorRefNeutral15] = {SkColorSetRGB(0x25, 0x25, 0x27)};
  mixer[kColorRefNeutral17] = {SkColorSetRGB(0x29, 0x29, 0x2d)};
  mixer[kColorRefNeutral20] = {SkColorSetRGB(0x30, 0x30, 0x32)};
  mixer[kColorRefNeutral22] = {SkColorSetRGB(0x34, 0x34, 0x38)};
  mixer[kColorRefNeutral24] = {SkColorSetRGB(0x38, 0x39, 0x3d)};
  mixer[kColorRefNeutral25] = {SkColorSetRGB(0x39, 0x39, 0x3b)};
  mixer[kColorRefNeutral30] = {SkColorSetRGB(0x46, 0x46, 0x49)};
  mixer[kColorRefNeutral35] = {SkColorSetRGB(0x52, 0x52, 0x56)};
  mixer[kColorRefNeutral40] = {SkColorSetRGB(0x5e, 0x5e, 0x62)};
  mixer[kColorRefNeutral50] = {SkColorSetRGB(0x78, 0x78, 0x7c)};
  mixer[kColorRefNeutral60] = {SkColorSetRGB(0x90, 0x90, 0x93)};
  mixer[kColorRefNeutral70] = {SkColorSetRGB(0xaa, 0xaa, 0xad)};
  mixer[kColorRefNeutral80] = {SkColorSetRGB(0xc9, 0xc9, 0xca)};
  mixer[kColorRefNeutral87] = {SkColorSetRGB(0xd9, 0xd9, 0xde)};
  mixer[kColorRefNeutral90] = {SkColorSetRGB(0xe4, 0xe4, 0xe5)};
  mixer[kColorRefNeutral92] = {SkColorSetRGB(0xe8, 0xe8, 0xeb)};
  mixer[kColorRefNeutral94] = {SkColorSetRGB(0xee, 0xee, 0xf1)};
  mixer[kColorRefNeutral95] = {SkColorSetRGB(0xf2, 0xf2, 0xf3)};
  mixer[kColorRefNeutral96] = {SkColorSetRGB(0xf4, 0xf4, 0xf6)};
  mixer[kColorRefNeutral98] = {SkColorSetRGB(0xfa, 0xfa, 0xfb)};
  mixer[kColorRefNeutral99] = {SkColorSetRGB(0xfc, 0xfc, 0xfe)};
  mixer[kColorRefNeutral100] = {SkColorSetRGB(0xff, 0xff, 0xff)};

  mixer[kColorRefNeutralVariant0] = {SkColorSetRGB(0x00, 0x00, 0x00)};
  mixer[kColorRefNeutralVariant5] = {SkColorSetRGB(0x14, 0x13, 0x17)};
  mixer[kColorRefNeutralVariant10] = {SkColorSetRGB(0x1c, 0x1b, 0x20)};
  mixer[kColorRefNeutralVariant15] = {SkColorSetRGB(0x25, 0x24, 0x2b)};
  mixer[kColorRefNeutralVariant20] = {SkColorSetRGB(0x31, 0x2f, 0x37)};
  mixer[kColorRefNeutralVariant25] = {SkColorSetRGB(0x39, 0x38, 0x40)};
  mixer[kColorRefNeutralVariant30] = {SkColorSetRGB(0x47, 0x45, 0x4f)};
  mixer[kColorRefNeutralVariant35] = {SkColorSetRGB(0x53, 0x51, 0x5c)};
  mixer[kColorRefNeutralVariant40] = {SkColorSetRGB(0x5f, 0x5d, 0x6a)};
  mixer[kColorRefNeutralVariant50] = {SkColorSetRGB(0x79, 0x77, 0x84)};
  mixer[kColorRefNeutralVariant60] = {SkColorSetRGB(0x91, 0x8f, 0x9a)};
  mixer[kColorRefNeutralVariant70] = {SkColorSetRGB(0xab, 0xa9, 0xb2)};
  mixer[kColorRefNeutralVariant80] = {SkColorSetRGB(0xc9, 0xc8, 0xcd)};
  mixer[kColorRefNeutralVariant90] = {SkColorSetRGB(0xe4, 0xe4, 0xe6)};
  mixer[kColorRefNeutralVariant95] = {SkColorSetRGB(0xf4, 0xf4, 0xf5)};
  mixer[kColorRefNeutralVariant98] = {SkColorSetRGB(0xfa, 0xfa, 0xf9)};
  mixer[kColorRefNeutralVariant99] = {SkColorSetRGB(0xfb, 0xfc, 0xfb)};
  mixer[kColorRefNeutralVariant100] = {SkColorSetRGB(0xff, 0xff, 0xff)};

  // Luxxle: primary scale built around brand navy #0000AD (pure blue).
  // Replaces Brave's blue-purple scale (was #4A46E0 family).
  mixer[kColorRefPrimary0] = {SkColorSetRGB(0x00, 0x00, 0x00)};
  mixer[kColorRefPrimary5] = {SkColorSetRGB(0x00, 0x00, 0x2a)};
  mixer[kColorRefPrimary10] = {SkColorSetRGB(0x00, 0x00, 0x55)};
  mixer[kColorRefPrimary15] = {SkColorSetRGB(0x00, 0x00, 0x6e)};
  mixer[kColorRefPrimary20] = {SkColorSetRGB(0x00, 0x00, 0x87)};
  mixer[kColorRefPrimary25] = {SkColorSetRGB(0x00, 0x00, 0x98)};
  mixer[kColorRefPrimary30] = {SkColorSetRGB(0x00, 0x00, 0xa2)};
  mixer[kColorRefPrimary35] = {SkColorSetRGB(0x00, 0x00, 0xa8)};
  mixer[kColorRefPrimary40] = {SkColorSetRGB(0x00, 0x00, 0xad)};  // --lux-blue
  mixer[kColorRefPrimary50] = {SkColorSetRGB(0x16, 0x49, 0xd8)};
  mixer[kColorRefPrimary60] = {SkColorSetRGB(0x39, 0x73, 0xff)};
  mixer[kColorRefPrimary70] = {SkColorSetRGB(0x75, 0xa7, 0xff)};
  mixer[kColorRefPrimary80] = {SkColorSetRGB(0x99, 0xc3, 0xff)};  // --lux-link-blue-dark
  mixer[kColorRefPrimary90] = {SkColorSetRGB(0xd0, 0xdb, 0xff)};
  mixer[kColorRefPrimary95] = {SkColorSetRGB(0xeb, 0xf0, 0xff)};
  mixer[kColorRefPrimary98] = {SkColorSetRGB(0xf5, 0xf7, 0xff)};
  mixer[kColorRefPrimary99] = {SkColorSetRGB(0xfa, 0xfb, 0xff)};
  mixer[kColorRefPrimary100] = {SkColorSetRGB(0xff, 0xff, 0xff)};

  // Default supporting surfaces stay neutral; accent roles reuse Luxxle blue.
  // User-selected theme colors still use AddGenerated below.
  mixer[kColorRefSecondary0] = {kColorRefNeutral0};
  mixer[kColorRefSecondary5] = {kColorRefNeutral5};
  mixer[kColorRefSecondary10] = {kColorRefNeutral10};
  mixer[kColorRefSecondary12] = {kColorRefNeutral12};
  mixer[kColorRefSecondary15] = {kColorRefNeutral15};
  mixer[kColorRefSecondary20] = {kColorRefNeutral20};
  mixer[kColorRefSecondary25] = {kColorRefNeutral25};
  mixer[kColorRefSecondary30] = {kColorRefNeutral30};
  mixer[kColorRefSecondary35] = {kColorRefNeutral35};
  mixer[kColorRefSecondary40] = {kColorRefNeutral40};
  mixer[kColorRefSecondary50] = {kColorRefNeutral50};
  mixer[kColorRefSecondary60] = {kColorRefNeutral60};
  mixer[kColorRefSecondary70] = {kColorRefNeutral70};
  mixer[kColorRefSecondary80] = {kColorRefNeutral80};
  mixer[kColorRefSecondary90] = {kColorRefNeutral90};
  mixer[kColorRefSecondary95] = {kColorRefNeutral95};
  mixer[kColorRefSecondary98] = {kColorRefNeutral98};
  mixer[kColorRefSecondary99] = {kColorRefNeutral99};
  mixer[kColorRefSecondary100] = {kColorRefNeutral100};

  mixer[kColorRefTertiary0] = {kColorRefPrimary0};
  mixer[kColorRefTertiary5] = {kColorRefPrimary5};
  mixer[kColorRefTertiary10] = {kColorRefPrimary10};
  mixer[kColorRefTertiary15] = {kColorRefPrimary15};
  mixer[kColorRefTertiary20] = {kColorRefPrimary20};
  mixer[kColorRefTertiary25] = {kColorRefPrimary25};
  mixer[kColorRefTertiary30] = {kColorRefPrimary30};
  mixer[kColorRefTertiary35] = {kColorRefPrimary35};
  mixer[kColorRefTertiary40] = {kColorRefPrimary40};
  mixer[kColorRefTertiary50] = {kColorRefPrimary50};
  mixer[kColorRefTertiary60] = {kColorRefPrimary60};
  mixer[kColorRefTertiary70] = {kColorRefPrimary70};
  mixer[kColorRefTertiary80] = {kColorRefPrimary80};
  mixer[kColorRefTertiary90] = {kColorRefPrimary90};
  mixer[kColorRefTertiary95] = {kColorRefPrimary95};
  mixer[kColorRefTertiary98] = {kColorRefPrimary98};
  mixer[kColorRefTertiary99] = {kColorRefPrimary99};
  mixer[kColorRefTertiary100] = {kColorRefPrimary100};
}

void AddGenerated(ColorProvider* provider,
                  SkColor seed_color,
                  ColorProviderKey::SchemeVariant variant) {
  auto palette = GeneratePalette(seed_color, variant);

  auto& mixer = provider->AddMixer();

  // Keep in sync with ui::AddGeneratedPalette() so Nala primitives that map to
  // ui::kColorRef* pick up accent theme colors.
  mixer[kColorRefPrimary0] = {palette->primary().get(0)};
  mixer[kColorRefPrimary5] = {palette->primary().get(5)};
  mixer[kColorRefPrimary10] = {palette->primary().get(10)};
  mixer[kColorRefPrimary15] = {palette->primary().get(15)};
  mixer[kColorRefPrimary20] = {palette->primary().get(20)};
  mixer[kColorRefPrimary25] = {palette->primary().get(25)};
  mixer[kColorRefPrimary30] = {palette->primary().get(30)};
  mixer[kColorRefPrimary35] = {palette->primary().get(35)};
  mixer[kColorRefPrimary40] = {palette->primary().get(40)};
  mixer[kColorRefPrimary50] = {palette->primary().get(50)};
  mixer[kColorRefPrimary60] = {palette->primary().get(60)};
  mixer[kColorRefPrimary70] = {palette->primary().get(70)};
  mixer[kColorRefPrimary80] = {palette->primary().get(80)};
  mixer[kColorRefPrimary90] = {palette->primary().get(90)};
  mixer[kColorRefPrimary95] = {palette->primary().get(95)};
  mixer[kColorRefPrimary98] = {palette->primary().get(98)};
  mixer[kColorRefPrimary99] = {palette->primary().get(99)};
  mixer[kColorRefPrimary100] = {palette->primary().get(100)};

  mixer[kColorRefSecondary0] = {palette->secondary().get(0)};
  mixer[kColorRefSecondary5] = {palette->secondary().get(5)};
  mixer[kColorRefSecondary10] = {palette->secondary().get(10)};
  mixer[kColorRefSecondary12] = {palette->secondary().get(12)};
  mixer[kColorRefSecondary15] = {palette->secondary().get(15)};
  mixer[kColorRefSecondary20] = {palette->secondary().get(20)};
  mixer[kColorRefSecondary25] = {palette->secondary().get(25)};
  mixer[kColorRefSecondary30] = {palette->secondary().get(30)};
  mixer[kColorRefSecondary35] = {palette->secondary().get(35)};
  mixer[kColorRefSecondary40] = {palette->secondary().get(40)};
  mixer[kColorRefSecondary50] = {palette->secondary().get(50)};
  mixer[kColorRefSecondary60] = {palette->secondary().get(60)};
  mixer[kColorRefSecondary70] = {palette->secondary().get(70)};
  mixer[kColorRefSecondary80] = {palette->secondary().get(80)};
  mixer[kColorRefSecondary90] = {palette->secondary().get(90)};
  mixer[kColorRefSecondary95] = {palette->secondary().get(95)};
  mixer[kColorRefSecondary98] = {palette->secondary().get(98)};
  mixer[kColorRefSecondary99] = {palette->secondary().get(99)};
  mixer[kColorRefSecondary100] = {palette->secondary().get(100)};

  mixer[kColorRefTertiary0] = {palette->tertiary().get(0)};
  mixer[kColorRefTertiary5] = {palette->tertiary().get(5)};
  mixer[kColorRefTertiary10] = {palette->tertiary().get(10)};
  mixer[kColorRefTertiary15] = {palette->tertiary().get(15)};
  mixer[kColorRefTertiary20] = {palette->tertiary().get(20)};
  mixer[kColorRefTertiary25] = {palette->tertiary().get(25)};
  mixer[kColorRefTertiary30] = {palette->tertiary().get(30)};
  mixer[kColorRefTertiary35] = {palette->tertiary().get(35)};
  mixer[kColorRefTertiary40] = {palette->tertiary().get(40)};
  mixer[kColorRefTertiary50] = {palette->tertiary().get(50)};
  mixer[kColorRefTertiary60] = {palette->tertiary().get(60)};
  mixer[kColorRefTertiary70] = {palette->tertiary().get(70)};
  mixer[kColorRefTertiary80] = {palette->tertiary().get(80)};
  mixer[kColorRefTertiary90] = {palette->tertiary().get(90)};
  mixer[kColorRefTertiary95] = {palette->tertiary().get(95)};
  mixer[kColorRefTertiary98] = {palette->tertiary().get(98)};
  mixer[kColorRefTertiary99] = {palette->tertiary().get(99)};
  mixer[kColorRefTertiary100] = {palette->tertiary().get(100)};

  mixer[kColorRefNeutral0] = {palette->neutral().get(0)};
  mixer[kColorRefNeutral4] = {palette->neutral().get(4)};
  mixer[kColorRefNeutral5] = {palette->neutral().get(5)};
  mixer[kColorRefNeutral6] = {palette->neutral().get(6)};
  mixer[kColorRefNeutral8] = {palette->neutral().get(8)};
  mixer[kColorRefNeutral10] = {palette->neutral().get(10)};
  mixer[kColorRefNeutral12] = {palette->neutral().get(12)};
  mixer[kColorRefNeutral15] = {palette->neutral().get(15)};
  mixer[kColorRefNeutral17] = {palette->neutral().get(17)};
  mixer[kColorRefNeutral20] = {palette->neutral().get(20)};
  mixer[kColorRefNeutral22] = {palette->neutral().get(22)};
  mixer[kColorRefNeutral24] = {palette->neutral().get(24)};
  mixer[kColorRefNeutral25] = {palette->neutral().get(25)};
  mixer[kColorRefNeutral30] = {palette->neutral().get(30)};
  mixer[kColorRefNeutral35] = {palette->neutral().get(35)};
  mixer[kColorRefNeutral40] = {palette->neutral().get(40)};
  mixer[kColorRefNeutral50] = {palette->neutral().get(50)};
  mixer[kColorRefNeutral60] = {palette->neutral().get(60)};
  mixer[kColorRefNeutral70] = {palette->neutral().get(70)};
  mixer[kColorRefNeutral80] = {palette->neutral().get(80)};
  mixer[kColorRefNeutral87] = {palette->neutral().get(87)};
  mixer[kColorRefNeutral90] = {palette->neutral().get(90)};
  mixer[kColorRefNeutral92] = {palette->neutral().get(92)};
  mixer[kColorRefNeutral94] = {palette->neutral().get(94)};
  mixer[kColorRefNeutral95] = {palette->neutral().get(95)};
  mixer[kColorRefNeutral96] = {palette->neutral().get(96)};
  mixer[kColorRefNeutral98] = {palette->neutral().get(98)};
  mixer[kColorRefNeutral99] = {palette->neutral().get(99)};
  mixer[kColorRefNeutral100] = {palette->neutral().get(100)};

  mixer[kColorRefNeutralVariant0] = {palette->neutral_variant().get(0)};
  mixer[kColorRefNeutralVariant5] = {palette->neutral_variant().get(5)};
  mixer[kColorRefNeutralVariant10] = {palette->neutral_variant().get(10)};
  mixer[kColorRefNeutralVariant15] = {palette->neutral_variant().get(15)};
  mixer[kColorRefNeutralVariant20] = {palette->neutral_variant().get(20)};
  mixer[kColorRefNeutralVariant25] = {palette->neutral_variant().get(25)};
  mixer[kColorRefNeutralVariant30] = {palette->neutral_variant().get(30)};
  mixer[kColorRefNeutralVariant35] = {palette->neutral_variant().get(35)};
  mixer[kColorRefNeutralVariant40] = {palette->neutral_variant().get(40)};
  mixer[kColorRefNeutralVariant50] = {palette->neutral_variant().get(50)};
  mixer[kColorRefNeutralVariant60] = {palette->neutral_variant().get(60)};
  mixer[kColorRefNeutralVariant70] = {palette->neutral_variant().get(70)};
  mixer[kColorRefNeutralVariant80] = {palette->neutral_variant().get(80)};
  mixer[kColorRefNeutralVariant90] = {palette->neutral_variant().get(90)};
  mixer[kColorRefNeutralVariant95] = {palette->neutral_variant().get(95)};
  mixer[kColorRefNeutralVariant98] = {palette->neutral_variant().get(98)};
  mixer[kColorRefNeutralVariant99] = {palette->neutral_variant().get(99)};
  mixer[kColorRefNeutralVariant100] = {palette->neutral_variant().get(100)};
}

}  // namespace

bool ShouldUseAccentTintedPalette(const ColorProviderKey& key) {
  return key.user_color.has_value() &&
         key.user_color_source !=
             ColorProviderKey::UserColorSource::kBaseline &&
         key.user_color_source != ColorProviderKey::UserColorSource::kGrayscale;
}

void AddBraveRefColorMixer(ColorProvider* provider,
                           const ColorProviderKey& key) {
  if (ShouldUseAccentTintedPalette(key)) {
    auto variant = key.scheme_variant.value_or(
        ColorProviderKey::SchemeVariant::kTonalSpot);
    SkColor user_color = key.user_color.value();
    if (user_color == SK_ColorBLACK) {
      user_color = SkColorSetRGB(0x01, 0x01, 0x01);
    }

    AddGenerated(provider, user_color, variant);
  } else {
    AddBaseline(provider);
  }
}

}  // namespace ui
