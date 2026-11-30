// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/tabs/tab_strip_action_container.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "base/feature_list.h"
#include "base/notimplemented.h"
#include "base/memory/weak_ptr.h"
#include "base/metrics/histogram_functions.h"
#include "base/metrics/histogram_macros.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/types/pass_key.h"
#include "brave/browser/browsing_data/luxxle_delete_data_filter.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service.h"
#include "brave/browser/ui/lux_chat/lux_chat_keyed_service_factory.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "cc/paint/paint_flags.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/actor/ui/actor_ui_metrics.h"
#include "chrome/browser/browsing_data/browsing_data_important_sites_util.h"
#include "chrome/browser/browsing_data/chrome_browsing_data_remover_constants.h"
#include "chrome/browser/glic/browser_ui/activity_list_bubble/glic_activity_list_bubble.h"
#include "chrome/browser/glic/browser_ui/activity_list_bubble/glic_activity_list_bubble_controller.h"
#include "chrome/browser/glic/browser_ui/glic_actor_nudge_controller.h"
#include "chrome/browser/glic/browser_ui/glic_nudge_controller.h"
#include "chrome/browser/glic/browser_ui/glic_split_button_controller.h"
#include "chrome/browser/glic/glic_profile_manager.h"
#include "chrome/browser/glic/host/glic.mojom.h"
#include "chrome/browser/glic/host/host.h"
#include "chrome/browser/glic/public/features.h"
#include "chrome/browser/glic/public/glic_enabling.h"
#include "chrome/browser/glic/public/glic_instance.h"
#include "chrome/browser/glic/public/glic_invoke_options.h"
#include "chrome/browser/glic/public/glic_keyed_service.h"
#include "chrome/browser/glic/public/glic_keyed_service_factory.h"
#include "chrome/browser/glic/public/service/glic_instance_coordinator.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/glic/public/service/legacy_glic_activity_manager.h"
#include "chrome/browser/tab_list/tab_list_interface.h"
#include "chrome/browser/ui/browser.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/browser_window/public/browser_window_features.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_style.h"
#include "chrome/browser/ui/ui_features.h"
#include "chrome/browser/ui/user_education/browser_user_education_interface.h"
#include "chrome/browser/ui/views/controls/hover_button.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/frame_separator.h"
#include "chrome/browser/ui/views/glic/glic_actor_task_icon.h"
#include "chrome/browser/ui/views/tabs/glic/glic_and_actor_buttons_container.h"
#include "chrome/browser/ui/views/tabs/glic/tab_strip_glic_actor_task_icon.h"
#include "chrome/browser/ui/views/tabs/glic/tab_strip_glic_button.h"
#include "chrome/browser/ui/views/tabs/tab_strip_control_button.h"
#include "chrome/browser/ui/views/tabs/tab_strip_nudge_button.h"
#include "chrome/common/chrome_features.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/generated_resources.h"
#include "components/browsing_data/core/browsing_data_utils.h"
#include "components/browsing_data/core/pref_names.h"
#include "components/content_settings/core/common/content_settings_types.h"
#include "components/feature_engagement/public/feature_constants.h"
#include "components/history/core/common/pref_names.h"
#include "components/omnibox/browser/vector_icons.h"
#include "components/prefs/pref_service.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/browsing_data_filter_builder.h"
#include "content/public/browser/browsing_data_remover.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/base_window.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/ui_base_types.h"
#include "ui/color/color_id.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/button/menu_button_controller.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/flex_layout.h"
#include "ui/views/layout/layout_provider.h"
#include "ui/views/mouse_watcher.h"
#include "ui/views/mouse_watcher_view_host.h"
#include "ui/views/style/typography.h"
#include "ui/views/style/typography_provider.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"

#if !BUILDFLAG(IS_ANDROID)
#include "base/feature_list.h"
#include "base/time/time.h"
#endif  // !BUILDFLAG(IS_ANDROID)

namespace {

constexpr base::TimeDelta kExpansionInDuration = base::Milliseconds(500);
constexpr base::TimeDelta kExpansionOutDuration = base::Milliseconds(250);
constexpr base::TimeDelta kOpacityInDuration = base::Milliseconds(300);
constexpr base::TimeDelta kOpacityOutDuration = base::Milliseconds(100);
constexpr base::TimeDelta kOpacityDelay = base::Milliseconds(100);
constexpr int kLuxxleDeleteBubbleWidth = 360;
constexpr SkColor kLuxxleBsodBlue = SkColorSetRGB(0x00, 0x00, 0xAD);
constexpr SkColor kLuxxleBsodBlueDeep = SkColorSetRGB(0x00, 0x00, 0x72);
constexpr SkColor kLuxxleBsodWhite = SkColorSetRGB(0xF8, 0xF8, 0xFA);
constexpr SkColor kLuxxleMatrixGreen = SkColorSetRGB(0x46, 0xFF, 0x8F);
constexpr SkColor kLuxxleFireRed = SkColorSetRGB(0xE8, 0x34, 0x20);
constexpr SkColor kLuxxleFireOrange = SkColorSetRGB(0xFF, 0x9E, 0x1B);
constexpr SkColor kLuxxleFireYellow = SkColorSetRGB(0xFF, 0xE0, 0x66);
constexpr SkColor kLuxxleChromeBlack = SkColorSetRGB(0x25, 0x25, 0x25);
constexpr int kLuxxleClearAnimationMs = 1450;
constexpr double kLuxxleClearDoneProgress = 0.66;
constexpr int kLuxxleClearAnimationStyleCount = 1;
constexpr int kLuxxleDeleteHoverRowRadius = 8;
constexpr int kLuxxleDeleteHoverRowHorizontalMargin = 22;
constexpr int kLuxxleDeleteHoverRowVerticalMargin = 10;

constexpr int kLargeSpaceBetweenButtons = 6;
constexpr int kInsideBorderAroundGlicButtons = 2;
constexpr int kOutsideBorderAroundGlicButtons = 11;
#if !BUILDFLAG(IS_MAC)
constexpr int kLargeSpaceBetweenSeparatorRight = 8;
constexpr int kLargeSpaceBetweenSeparatorLeft = 2;
#endif  // !BUILDFLAG(IS_MAC)
using TaskIconAnimationMode = glic::AnimationMode;

enum class LuxxleClearAnimationStyle {
  kBsod = 0,
  kMatrix = 1,
  kFire = 2,
  kPrism = 3,
};

std::unique_ptr<views::ImageView> CreateLuxxleDeleteBubbleIcon(
    const gfx::VectorIcon& icon,
    ui::ColorId color_id = ui::kColorIcon,
    int icon_size = 18) {
  auto icon_view = std::make_unique<views::ImageView>();
  icon_view->SetImage(
      ui::ImageModel::FromVectorIcon(icon, color_id, icon_size));
  icon_view->SetPreferredSize(gfx::Size(36, 36));
  return icon_view;
}

void StyleLuxxleDeleteHoverRow(HoverButton* button) {
  button->SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(12, 18)));
  button->SetProperty(views::kMarginsKey,
                      gfx::Insets::VH(kLuxxleDeleteHoverRowVerticalMargin,
                                      kLuxxleDeleteHoverRowHorizontalMargin));
  views::InstallRoundRectHighlightPathGenerator(button, gfx::Insets(),
                                                kLuxxleDeleteHoverRowRadius);
}

std::u16string GetLuxxleDeleteTimePeriodLabel(
    browsing_data::TimePeriod time_period) {
  switch (time_period) {
    case browsing_data::TimePeriod::LAST_15_MINUTES:
      return u"last 15 minutes";
    case browsing_data::TimePeriod::LAST_HOUR:
      return u"last hour";
    case browsing_data::TimePeriod::LAST_DAY:
      return u"last day";
    case browsing_data::TimePeriod::LAST_WEEK:
      return u"last week";
    case browsing_data::TimePeriod::FOUR_WEEKS:
      return u"last 4 weeks";
    case browsing_data::TimePeriod::ALL_TIME:
      return u"all time";
    case browsing_data::TimePeriod::OLDER_THAN_30_DAYS:
      return u"items older than 30 days";
  }
}

std::u16string JoinLuxxleDeleteDataTypes(
    const std::vector<std::u16string>& selected_types) {
  if (selected_types.empty()) {
    return u"nothing";
  }

  std::u16string text;
  for (size_t i = 0; i < selected_types.size(); ++i) {
    if (i > 0) {
      text += i == selected_types.size() - 1 ? u", and " : u", ";
    }
    text += selected_types[i];
  }
  return text;
}

double ClampLuxxleProgress(double value) {
  return std::clamp(value, 0.0, 1.0);
}

int LuxxleNoise(int x, int y, int salt) {
  uint32_t value = static_cast<uint32_t>(x) * 1103515245u;
  value ^= static_cast<uint32_t>(y) * 12345u;
  value ^= static_cast<uint32_t>(salt) * 2654435761u;
  value ^= value >> 16;
  value *= 2246822519u;
  value ^= value >> 13;
  return static_cast<int>(value & 0x7fffffff);
}

const char16_t* GetLuxxleDataGlyph(int seed) {
  switch (seed % 18) {
    case 0:
      return u"DATA";
    case 1:
      return u"0x00";
    case 2:
      return u"NULL";
    case 3:
      return u"TRACE";
    case 4:
      return u"CACHE";
    case 5:
      return u"COOKIE";
    case 6:
      return u"HIST";
    case 7:
      return u"0101";
    case 8:
      return u"FLUSH";
    case 9:
      return u"LOCAL";
    case 10:
      return u"PURGE";
    case 11:
      return u"0xAD";
    case 12:
      return u"/dev/null";
    case 13:
      return u"WIPE";
    case 14:
      return u"INDEX";
    case 15:
      return u"SHRED";
    case 16:
      return u"0000";
    default:
      return u"DATA";
  }
}

const char16_t* GetLuxxleClearPhase(double progress) {
  if (progress < 0.22) {
    return u"LOCKING LOCAL SESSION";
  }
  if (progress < 0.46) {
    return u"SHREDDING CACHE MAP";
  }
  if (progress < 0.68) {
    return u"COOKIES -> NULL";
  }
  if (progress < 0.9) {
    return u"DISSOLVING TRACE DATA";
  }
  return u"CLEAR COMPLETE";
}

LuxxleClearAnimationStyle GetNextLuxxleClearAnimationStyle() {
  static int next_animation = 0;
  const LuxxleClearAnimationStyle style =
      static_cast<LuxxleClearAnimationStyle>(next_animation);
  next_animation = (next_animation + 1) % kLuxxleClearAnimationStyleCount;
  return style;
}

const char16_t* GetLuxxleDataArtLine(int row) {
  switch (row) {
    case 0:
      return u"########    ####    ########    ####";
    case 1:
      return u"##     ##  ##  ##      ##      ##  ##";
    case 2:
      return u"##     ## ##    ##     ##     ##    ##";
    case 3:
      return u"##     ## ########     ##     ########";
    default:
      return u"########  ##    ##     ##     ##    ##";
  }
}

void DrawLuxxleCrtField(gfx::Canvas* canvas,
                        const gfx::Rect& bounds,
                        double progress) {
  canvas->DrawColor(kLuxxleBsodBlue);

  cc::PaintFlags flags;
  flags.setAntiAlias(true);

  flags.setColor(SkColorSetA(kLuxxleBsodWhite, 20));
  canvas->DrawCircle(bounds.CenterPoint(),
                     std::min(bounds.width(), bounds.height()) * 0.32f, flags);

  flags.setColor(SkColorSetA(kLuxxleBsodBlueDeep, 96));
  canvas->DrawRect(gfx::RectF(bounds.x(), bounds.y(), bounds.width(), 48),
                   flags);
  canvas->DrawRect(
      gfx::RectF(bounds.x(), bounds.bottom() - 56, bounds.width(), 56), flags);

  flags.setColor(SkColorSetA(SK_ColorBLACK, 42));
  for (int y = bounds.y(); y < bounds.bottom(); y += 5) {
    canvas->DrawRect(gfx::RectF(bounds.x(), y, bounds.width(), 1), flags);
  }

  flags.setColor(SkColorSetA(kLuxxleBsodWhite, 18));
  for (int x = bounds.x() + 24; x < bounds.right(); x += 72) {
    canvas->DrawLine(
        gfx::PointF(x, bounds.y()),
        gfx::PointF(x + std::sin(progress * 6.0 + x) * 10, bounds.bottom()),
        flags);
  }

  for (int i = 0; i < 260; ++i) {
    const int seed = LuxxleNoise(i, 17, 91);
    const int x = bounds.x() + seed % std::max(1, bounds.width());
    const int y =
        bounds.y() + LuxxleNoise(i, 29, 117) % std::max(1, bounds.height());
    const int alpha = 18 + (seed % 52);
    flags.setColor(SkColorSetA(kLuxxleBsodWhite, alpha));
    const int size = 1 + (seed % 3 == 0 ? 1 : 0);
    canvas->DrawRect(gfx::RectF(x, y, size, size), flags);
  }
}

void DrawLuxxleDataRain(gfx::Canvas* canvas,
                        const gfx::Rect& bounds,
                        double progress,
                        const gfx::FontList& font) {
  const double clearing_phase = ClampLuxxleProgress((progress - 0.32) / 0.62);
  for (int i = 0; i < 520; ++i) {
    const int seed = LuxxleNoise(i, 41, 233);
    const int column_width = 46 + seed % 48;
    const int column =
        i % std::max(1, bounds.width() / std::max(1, column_width) + 5);
    const int field_height = std::max(1, bounds.height() + 240);
    const int base_x =
        bounds.x() - 80 + column * column_width + (seed % 23) - 11;
    const int base_y =
        bounds.y() - 120 + LuxxleNoise(i, 59, 271) % field_height;
    const double speed = 120.0 + (seed % 300);
    const double y =
        bounds.y() - 120 +
        std::fmod(base_y - bounds.y() + 120 + progress * speed * 3.8,
                  field_height);
    const double drift =
        std::sin(progress * 8.0 + static_cast<double>(seed % 628) / 100.0) *
        (3.0 + clearing_phase * 24.0);
    const double vanish_delay = (seed % 100) / 100.0 * 0.28;
    const double vanish =
        ClampLuxxleProgress((progress - 0.55 - vanish_delay) / 0.28);
    int alpha = static_cast<int>((1.0 - vanish) * (64 + seed % 170));
    if ((seed + static_cast<int>(progress * 72.0)) % 13 == 0) {
      alpha = static_cast<int>(alpha * 0.28);
    }
    if (alpha <= 0) {
      continue;
    }

    const std::u16string glyph(GetLuxxleDataGlyph(seed));
    canvas->DrawStringRectWithFlags(glyph, font,
                                    SkColorSetA(kLuxxleBsodWhite, alpha),
                                    gfx::Rect(static_cast<int>(base_x + drift),
                                              static_cast<int>(y), 96, 18),
                                    gfx::Canvas::TEXT_ALIGN_LEFT);
  }
}

void DrawLuxxleAsciiData(gfx::Canvas* canvas,
                         const gfx::Rect& bounds,
                         double progress) {
  const int char_width = std::clamp(bounds.width() / 72, 9, 18);
  const int line_height = char_width + 7;
  const int art_width = 38 * char_width;
  const int start_x = bounds.CenterPoint().x() - art_width / 2;
  const int start_y = bounds.CenterPoint().y() - line_height * 4;
  const gfx::FontList ascii_font(
      {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL,
      char_width + 3, gfx::Font::Weight::BOLD);

  for (int row = 0; row < 5; ++row) {
    const std::u16string line(GetLuxxleDataArtLine(row));
    for (size_t column = 0; column < line.size(); ++column) {
      if (line[column] == u' ') {
        continue;
      }

      const int seed =
          LuxxleNoise(static_cast<int>(column), row, 401 + row * 17);
      const double local_delay = (seed % 100) / 100.0 * 0.28;
      const double dissolve =
          ClampLuxxleProgress((progress - 0.18 - local_delay) / 0.66);
      const double scatter = dissolve * dissolve;
      const double angle = static_cast<double>(seed % 628) / 100.0;
      const int x = start_x + static_cast<int>(column) * char_width +
                    static_cast<int>(std::cos(angle) * scatter * 210.0);
      const int y =
          start_y + row * line_height +
          static_cast<int>(std::sin(angle) * scatter * 140.0 + scatter * 90.0);
      int alpha = static_cast<int>((1.0 - dissolve) * 255);
      if ((seed + static_cast<int>(progress * 90.0)) % 11 == 0) {
        alpha = static_cast<int>(alpha * 0.34);
      }
      if (alpha <= 0) {
        continue;
      }

      canvas->DrawStringRectWithFlags(
          std::u16string(1, line[column]), ascii_font,
          SkColorSetA(kLuxxleBsodWhite, alpha),
          gfx::Rect(x, y, char_width + 8, line_height + 4),
          gfx::Canvas::TEXT_ALIGN_LEFT);
    }
  }

  const double panel_alpha =
      1.0 - ClampLuxxleProgress((progress - 0.62) / 0.14);
  if (panel_alpha <= 0) {
    return;
  }

  const gfx::FontList status_font(
      {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL, 16,
      gfx::Font::Weight::NORMAL);
  const int alpha = static_cast<int>(panel_alpha * 230);
  canvas->DrawStringRectWithFlags(
      GetLuxxleClearPhase(progress), status_font,
      SkColorSetA(kLuxxleBsodWhite, alpha),
      gfx::Rect(bounds.x(), start_y + line_height * 6 + 20, bounds.width(), 28),
      gfx::Canvas::TEXT_ALIGN_CENTER);

  cc::PaintFlags line_flags;
  line_flags.setAntiAlias(true);
  line_flags.setColor(SkColorSetA(kLuxxleBsodWhite, alpha / 2));
  const int bar_width =
      static_cast<int>(std::min(1.0, progress * 1.35) * bounds.width() * 0.42);
  const int bar_x = bounds.CenterPoint().x() - bounds.width() * 21 / 100;
  const int bar_y = start_y + line_height * 6 + 54;
  canvas->DrawRect(gfx::RectF(bar_x, bar_y, bar_width, 2), line_flags);
}

void DrawLuxxleBsodSuccess(gfx::Canvas* canvas,
                           const gfx::Rect& bounds,
                           double progress) {
  const double appear = ClampLuxxleProgress((progress - 0.72) / 0.16);
  if (appear <= 0) {
    return;
  }

  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setColor(
      SkColorSetA(kLuxxleBsodBlueDeep, static_cast<int>(appear * 150)));
  canvas->DrawRect(gfx::RectF(bounds), flags);

  const gfx::PointF center(bounds.CenterPoint());
  const int check_size =
      std::clamp(std::min(bounds.width(), bounds.height()) / 7, 72, 132);

  flags.setStyle(cc::PaintFlags::kStroke_Style);
  flags.setStrokeCap(cc::PaintFlags::kRound_Cap);
  flags.setStrokeWidth(6.0f);
  flags.setColor(SkColorSetA(kLuxxleBsodWhite, static_cast<int>(appear * 62)));
  canvas->DrawCircle(center, check_size * 0.62f + appear * 20.0f, flags);

  flags.setStrokeWidth(std::max(8.0f, check_size / 10.0f));
  flags.setColor(SkColorSetA(kLuxxleBsodWhite, static_cast<int>(appear * 255)));
  const float check_y = center.y() - check_size * 0.12f;
  canvas->DrawLine(gfx::PointF(center.x() - check_size * 0.36f, check_y),
                   gfx::PointF(center.x() - check_size * 0.08f,
                               check_y + check_size * 0.28f),
                   flags);
  canvas->DrawLine(gfx::PointF(center.x() - check_size * 0.08f,
                               check_y + check_size * 0.28f),
                   gfx::PointF(center.x() + check_size * 0.46f,
                               check_y - check_size * 0.34f),
                   flags);

  const int title_size =
      std::clamp(std::min(bounds.width(), bounds.height()) / 18, 28, 48);
  const gfx::FontList title_font(
      {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL,
      title_size, gfx::Font::Weight::BOLD);
  canvas->DrawStringRectWithFlags(
      u"DATA CLEARED", title_font,
      SkColorSetA(kLuxxleBsodWhite, static_cast<int>(appear * 255)),
      gfx::Rect(bounds.x(), static_cast<int>(center.y() + check_size * 0.62f),
                bounds.width(), title_size + 12),
      gfx::Canvas::TEXT_ALIGN_CENTER);
}

[[maybe_unused]] void DrawLuxxleBsodClearAnimation(gfx::Canvas* canvas,
                                                   const gfx::Rect& bounds,
                                                   double progress) {
  DrawLuxxleCrtField(canvas, bounds, progress);
  const gfx::FontList rain_font({"Consolas", "Cascadia Mono", "Lucida Console"},
                                gfx::Font::NORMAL, 12,
                                gfx::Font::Weight::NORMAL);
  DrawLuxxleDataRain(canvas, bounds, progress, rain_font);
  DrawLuxxleAsciiData(canvas, bounds, progress);
  DrawLuxxleBsodSuccess(canvas, bounds, progress);
}

[[maybe_unused]] void DrawLuxxleMatrixClearAnimation(gfx::Canvas* canvas,
                                                     const gfx::Rect& bounds,
                                                     double progress) {
  canvas->DrawColor(SkColorSetRGB(0x02, 0x08, 0x05));

  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setColor(SkColorSetA(kLuxxleMatrixGreen, 16));
  for (int y = bounds.y(); y < bounds.bottom(); y += 6) {
    canvas->DrawRect(gfx::RectF(bounds.x(), y, bounds.width(), 1), flags);
  }

  const gfx::FontList rain_font({"Consolas", "Cascadia Mono", "Lucida Console"},
                                gfx::Font::NORMAL, 13, gfx::Font::Weight::BOLD);
  const double vanish_phase = ClampLuxxleProgress((progress - 0.62) / 0.28);
  for (int i = 0; i < 390; ++i) {
    const int seed = LuxxleNoise(i, 83, 719);
    const int lane_width = std::max(1, bounds.width() + 120);
    const int field_height = std::max(1, bounds.height() + 260);
    const int x = bounds.x() - 60 + seed % lane_width;
    const double fall_speed = 220.0 + (seed % 420);
    const double y = bounds.y() - 160 +
                     std::fmod(LuxxleNoise(i, 97, 811) % field_height +
                                   progress * fall_speed * 4.2,
                               field_height);
    const double stream_position = static_cast<double>(seed % 100) / 100.0;
    const double dissolve =
        ClampLuxxleProgress((vanish_phase - stream_position * 0.34) / 0.72);
    int alpha = static_cast<int>((1.0 - dissolve) * (60 + seed % 190));
    if ((seed + static_cast<int>(progress * 120.0)) % 9 == 0) {
      alpha = 255;
    }
    if (alpha <= 0) {
      continue;
    }

    const SkColor glyph_color =
        (seed % 11 == 0) ? kLuxxleBsodWhite : kLuxxleMatrixGreen;
    canvas->DrawStringRectWithFlags(GetLuxxleDataGlyph(seed), rain_font,
                                    SkColorSetA(glyph_color, alpha),
                                    gfx::Rect(x, static_cast<int>(y), 90, 18),
                                    gfx::Canvas::TEXT_ALIGN_LEFT);
  }

  const double title_alpha = 1.0 - ClampLuxxleProgress((progress - 0.74) / 0.2);
  if (title_alpha <= 0) {
    return;
  }

  const gfx::FontList title_font(
      {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL, 24,
      gfx::Font::Weight::BOLD);
  canvas->DrawStringRectWithFlags(
      u"DATA EXITING THE GRID", title_font,
      SkColorSetA(kLuxxleMatrixGreen, static_cast<int>(title_alpha * 245)),
      gfx::Rect(bounds.x(), bounds.CenterPoint().y() - 18, bounds.width(), 36),
      gfx::Canvas::TEXT_ALIGN_CENTER);

  flags.setColor(
      SkColorSetA(kLuxxleMatrixGreen, static_cast<int>(title_alpha * 130)));
  const int sweep_y =
      bounds.y() + static_cast<int>(bounds.height() * progress * 1.12);
  canvas->DrawRect(gfx::RectF(bounds.x(), sweep_y, bounds.width(), 3), flags);
}

[[maybe_unused]] void DrawLuxxleFireClearAnimation(gfx::Canvas* canvas,
                                                   const gfx::Rect& bounds,
                                                   double progress) {
  canvas->DrawColor(SkColorSetRGB(0x1B, 0x1B, 0x1B));

  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  const double grow = ClampLuxxleProgress(progress / 0.38);
  const double fade = 1.0 - ClampLuxxleProgress((progress - 0.84) / 0.16);

  for (int i = 0; i < 180; ++i) {
    const int seed = LuxxleNoise(i, 127, 997);
    const double x =
        bounds.x() + (seed % std::max(1, bounds.width())) +
        std::sin(progress * 10.0 + static_cast<double>(seed % 628) / 100.0) *
            28.0;
    const double lift =
        progress * (bounds.height() * 1.08 + static_cast<double>(seed % 240));
    const double y = bounds.bottom() + 80 -
                     std::fmod((seed % 420) + lift, bounds.height() + 180);
    const double height_ratio =
        1.0 - ClampLuxxleProgress((bounds.bottom() - y) / bounds.height());
    const int radius =
        18 + seed % 46 + static_cast<int>(std::sin(progress * 8.0 + seed) * 8);
    const SkColor color =
        seed % 5 == 0 ? kLuxxleFireYellow
                      : (seed % 2 == 0 ? kLuxxleFireOrange : kLuxxleFireRed);
    const int alpha = static_cast<int>((70 + seed % 155) * grow * fade *
                                       (0.55 + height_ratio * 0.45));
    if (alpha <= 0) {
      continue;
    }
    flags.setColor(SkColorSetA(color, alpha));
    canvas->DrawCircle(
        gfx::PointF(static_cast<float>(x), static_cast<float>(y)),
        radius * (0.7f + grow * 0.35f), flags);
  }

  const gfx::FontList ember_font(
      {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL, 12,
      gfx::Font::Weight::BOLD);
  for (int i = 0; i < 86; ++i) {
    const int seed = LuxxleNoise(i, 151, 1061);
    const double vanish = ClampLuxxleProgress((progress - 0.42) / 0.46);
    const int alpha = static_cast<int>((1.0 - vanish) * (90 + seed % 150));
    if (alpha <= 0) {
      continue;
    }
    const int x = bounds.x() + seed % std::max(1, bounds.width());
    const int y = bounds.bottom() -
                  static_cast<int>((progress * (180 + seed % 360)) +
                                   (seed % std::max(1, bounds.height())));
    canvas->DrawStringRectWithFlags(GetLuxxleDataGlyph(seed), ember_font,
                                    SkColorSetA(kLuxxleFireYellow, alpha),
                                    gfx::Rect(x, y, 88, 18),
                                    gfx::Canvas::TEXT_ALIGN_LEFT);
  }

  const double title_alpha =
      1.0 - ClampLuxxleProgress((progress - 0.76) / 0.22);
  if (title_alpha > 0) {
    const gfx::FontList title_font(
        {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL, 22,
        gfx::Font::Weight::BOLD);
    canvas->DrawStringRectWithFlags(
        u"BURNING LOCAL TRACE DATA", title_font,
        SkColorSetA(kLuxxleFireYellow, static_cast<int>(title_alpha * 240)),
        gfx::Rect(bounds.x(), bounds.CenterPoint().y() - 18, bounds.width(),
                  36),
        gfx::Canvas::TEXT_ALIGN_CENTER);
  }
}

[[maybe_unused]] void DrawLuxxlePrismClearAnimation(gfx::Canvas* canvas,
                                                    const gfx::Rect& bounds,
                                                    double progress) {
  canvas->DrawColor(kLuxxleChromeBlack);

  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  const gfx::Point center = bounds.CenterPoint();
  const double collapse = ClampLuxxleProgress((progress - 0.14) / 0.72);

  for (int i = 0; i < 72; ++i) {
    const int seed = LuxxleNoise(i, 173, 1433);
    const double angle = static_cast<double>(seed % 628) / 100.0;
    const double distance =
        (1.0 - collapse) *
        (120 + seed % (std::max(bounds.width(), bounds.height()) / 2 + 1));
    const int x = center.x() + static_cast<int>(std::cos(angle) * distance);
    const int y = center.y() + static_cast<int>(std::sin(angle) * distance);
    const SkColor color =
        seed % 3 == 0 ? kLuxxleBsodBlue
                      : (seed % 3 == 1 ? kLuxxleBsodWhite
                                       : SkColorSetRGB(0x6B, 0x6C, 0x71));
    const int alpha =
        static_cast<int>((1.0 - ClampLuxxleProgress((progress - 0.84) / 0.14)) *
                         (80 + seed % 150));
    flags.setColor(SkColorSetA(color, alpha));
    canvas->DrawLine(
        gfx::PointF(center.x(), center.y()),
        gfx::PointF(x + std::sin(progress * 18.0 + seed) * 34.0, y), flags);

    const int side = 8 + seed % 22;
    canvas->DrawRect(gfx::RectF(x - side / 2, y - side / 2, side, side), flags);
  }

  const gfx::FontList title_font(
      {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL, 30,
      gfx::Font::Weight::BOLD);
  const double title_alpha = 1.0 - ClampLuxxleProgress((progress - 0.7) / 0.24);
  const int offset = static_cast<int>(std::sin(progress * 64.0) * 12.0 *
                                      (1.0 - title_alpha + 0.35));
  canvas->DrawStringRectWithFlags(
      u"DATA", title_font,
      SkColorSetA(kLuxxleBsodBlue, static_cast<int>(title_alpha * 190)),
      gfx::Rect(bounds.x() + offset, center.y() - 34, bounds.width(), 42),
      gfx::Canvas::TEXT_ALIGN_CENTER);
  canvas->DrawStringRectWithFlags(
      u"DATA", title_font,
      SkColorSetA(kLuxxleBsodWhite, static_cast<int>(title_alpha * 245)),
      gfx::Rect(bounds.x() - offset, center.y() - 30, bounds.width(), 42),
      gfx::Canvas::TEXT_ALIGN_CENTER);

  const gfx::FontList caption_font(
      {"Consolas", "Cascadia Mono", "Lucida Console"}, gfx::Font::NORMAL, 14,
      gfx::Font::Weight::NORMAL);
  canvas->DrawStringRectWithFlags(
      u"COLLAPSING LOCAL STATE", caption_font,
      SkColorSetA(kLuxxleBsodWhite, static_cast<int>(title_alpha * 180)),
      gfx::Rect(bounds.x(), center.y() + 18, bounds.width(), 24),
      gfx::Canvas::TEXT_ALIGN_CENTER);
}

SkColor GetLuxxleClearProgressBackground(
    [[maybe_unused]] LuxxleClearAnimationStyle style) {
  return kLuxxleBsodBlue;
}

void DrawLuxxleProgressClearAnimation(gfx::Canvas* canvas,
                                      const gfx::Rect& bounds,
                                      double progress,
                                      LuxxleClearAnimationStyle style) {
  canvas->DrawColor(GetLuxxleClearProgressBackground(style));

  cc::PaintFlags flags;
  flags.setAntiAlias(true);

  flags.setColor(SkColorSetA(SK_ColorBLACK, 22));
  for (int y = bounds.y(); y < bounds.bottom(); y += 5) {
    canvas->DrawRect(gfx::RectF(bounds.x(), y, bounds.width(), 1), flags);
  }

  const gfx::Point center = bounds.CenterPoint();
  const int panel_width = std::clamp(bounds.width() / 3, 340, 560);
  const int panel_x = center.x() - panel_width / 2;
  const double load_progress =
      ClampLuxxleProgress(progress / kLuxxleClearDoneProgress);
  const bool show_done = progress >= kLuxxleClearDoneProgress;
  const double loading_alpha = show_done ? 0.0 : 1.0;

  if (loading_alpha > 0.0) {
    const gfx::FontList title_font({"Segoe UI", "Arial"}, gfx::Font::NORMAL, 34,
                                   gfx::Font::Weight::BOLD);
    canvas->DrawStringRectWithFlags(
        u"Deleting Data", title_font,
        SkColorSetA(kLuxxleBsodWhite, static_cast<int>(loading_alpha * 255)),
        gfx::Rect(bounds.x(), center.y() - 74, bounds.width(), 46),
        gfx::Canvas::TEXT_ALIGN_CENTER);

    const gfx::FontList caption_font({"Segoe UI", "Arial"}, gfx::Font::NORMAL,
                                     15, gfx::Font::Weight::NORMAL);
    canvas->DrawStringRectWithFlags(
        u"Clearing local browsing data", caption_font,
        SkColorSetA(kLuxxleBsodWhite, static_cast<int>(loading_alpha * 210)),
        gfx::Rect(bounds.x(), center.y() - 26, bounds.width(), 28),
        gfx::Canvas::TEXT_ALIGN_CENTER);

    const gfx::RectF track(panel_x, center.y() + 24, panel_width, 10);
    flags.setStyle(cc::PaintFlags::kFill_Style);
    flags.setColor(
        SkColorSetA(kLuxxleBsodWhite, static_cast<int>(loading_alpha * 58)));
    canvas->DrawRoundRect(track, 5, flags);

    flags.setColor(
        SkColorSetA(kLuxxleBsodWhite, static_cast<int>(loading_alpha * 240)));
    canvas->DrawRoundRect(
        gfx::RectF(
            track.x(), track.y(),
            std::max(10.0f, track.width() * static_cast<float>(load_progress)),
            track.height()),
        5, flags);
  }

  if (!show_done) {
    return;
  }

  const int check_size =
      std::clamp(std::min(bounds.width(), bounds.height()) / 8, 82, 132);
  const gfx::PointF check_center(center.x(), center.y() - 24);

  flags.setStyle(cc::PaintFlags::kStroke_Style);
  flags.setStrokeCap(cc::PaintFlags::kRound_Cap);
  flags.setStrokeWidth(5.0f);
  flags.setColor(SkColorSetA(kLuxxleBsodWhite, 80));
  canvas->DrawCircle(check_center, check_size * 0.58f, flags);

  flags.setStrokeWidth(std::max(8.0f, check_size / 10.0f));
  flags.setColor(kLuxxleBsodWhite);
  const float check_y = check_center.y() - check_size * 0.08f;
  canvas->DrawLine(gfx::PointF(check_center.x() - check_size * 0.36f, check_y),
                   gfx::PointF(check_center.x() - check_size * 0.08f,
                               check_y + check_size * 0.28f),
                   flags);
  canvas->DrawLine(gfx::PointF(check_center.x() - check_size * 0.08f,
                               check_y + check_size * 0.28f),
                   gfx::PointF(check_center.x() + check_size * 0.44f,
                               check_y - check_size * 0.34f),
                   flags);

  const gfx::FontList done_font({"Segoe UI", "Arial"}, gfx::Font::NORMAL, 34,
                                gfx::Font::Weight::BOLD);
  canvas->DrawStringRectWithFlags(
      u"Data Deleted", done_font, kLuxxleBsodWhite,
      gfx::Rect(bounds.x(), center.y() + 56, bounds.width(), 46),
      gfx::Canvas::TEXT_ALIGN_CENTER);
}

class LuxxleDeleteDataPreviewView : public views::View {
 public:
  LuxxleDeleteDataPreviewView() { SetPreferredSize(gfx::Size(0, 104)); }
  LuxxleDeleteDataPreviewView(const LuxxleDeleteDataPreviewView&) = delete;
  LuxxleDeleteDataPreviewView& operator=(const LuxxleDeleteDataPreviewView&) =
      delete;
  ~LuxxleDeleteDataPreviewView() override = default;

  void OnPaint(gfx::Canvas* canvas) override {
    views::View::OnPaint(canvas);
    const gfx::Rect bounds = GetLocalBounds();

    const gfx::RectF screen(bounds.x() + 38, bounds.y() + 12,
                            bounds.width() - 76, 78);
    cc::PaintFlags flags;
    flags.setAntiAlias(true);

    flags.setColor(SkColorSetRGB(0x32, 0x32, 0x32));
    canvas->DrawRoundRect(screen, 14, flags);

    flags.setStyle(cc::PaintFlags::kStroke_Style);
    flags.setStrokeWidth(1.0f);
    flags.setColor(SkColorSetA(kLuxxleBsodWhite, 48));
    canvas->DrawRoundRect(screen, 14, flags);
    flags.setStyle(cc::PaintFlags::kFill_Style);

    const float left = screen.x() + 22;
    const float top = screen.y() + 16;
    for (int row = 0; row < 4; ++row) {
      const int seed = LuxxleNoise(row, 7, 31);
      const float y = top + row * 13;
      flags.setColor(SkColorSetA(kLuxxleBsodWhite, 42 + seed % 48));
      canvas->DrawRoundRect(gfx::RectF(left, y, 16, 6), 3, flags);
      flags.setColor(SkColorSetA(kLuxxleBsodWhite, 64 + seed % 58));
      canvas->DrawRoundRect(gfx::RectF(left + 24, y, 82 + seed % 42, 6), 3,
                            flags);
    }

    for (int i = 0; i < 32; ++i) {
      const int seed = LuxxleNoise(i, 19, 73);
      const float x = screen.x() + 146 + seed % 66;
      const float y = screen.y() + 15 + LuxxleNoise(i, 23, 89) % 48;
      flags.setColor(SkColorSetA(kLuxxleBsodWhite, 34 + seed % 88));
      const float side = 2 + seed % 3;
      canvas->DrawRect(gfx::RectF(x, y, side, side), flags);
    }

    const gfx::PointF check_center(screen.right() - 36, screen.y() + 39);
    flags.setColor(SkColorSetA(kLuxxleBsodWhite, 236));
    canvas->DrawCircle(check_center, 15, flags);
    flags.setStyle(cc::PaintFlags::kStroke_Style);
    flags.setStrokeCap(cc::PaintFlags::kRound_Cap);
    flags.setStrokeWidth(3.0f);
    flags.setColor(kLuxxleChromeBlack);
    canvas->DrawLine(gfx::PointF(check_center.x() - 7, check_center.y()),
                     gfx::PointF(check_center.x() - 2, check_center.y() + 5),
                     flags);
    canvas->DrawLine(gfx::PointF(check_center.x() - 2, check_center.y() + 5),
                     gfx::PointF(check_center.x() + 8, check_center.y() - 7),
                     flags);
  }
};

class LuxxleClearDataOverlayView : public views::View,
                                   public gfx::AnimationDelegate {
 public:
  explicit LuxxleClearDataOverlayView(LuxxleClearAnimationStyle style)
      : style_(style), animation_(this) {
    animation_.SetSlideDuration(base::Milliseconds(kLuxxleClearAnimationMs));
  }
  LuxxleClearDataOverlayView(const LuxxleClearDataOverlayView&) = delete;
  LuxxleClearDataOverlayView& operator=(const LuxxleClearDataOverlayView&) =
      delete;
  ~LuxxleClearDataOverlayView() override = default;

  void Start() { animation_.Show(); }

  void OnPaint(gfx::Canvas* canvas) override {
    views::View::OnPaint(canvas);
    const double progress = animation_.GetCurrentValue();
    const gfx::Rect bounds = GetLocalBounds();
    DrawLuxxleProgressClearAnimation(canvas, bounds, progress, style_);
  }

  void AnimationProgressed(const gfx::Animation* animation) override {
    SchedulePaint();
  }

  void AnimationEnded(const gfx::Animation* animation) override {
    if (GetWidget()) {
      GetWidget()->Close();
    }
  }

 private:
  const LuxxleClearAnimationStyle style_;
  gfx::SlideAnimation animation_;
};

void ShowLuxxleClearDataOverlay(BrowserWindowInterface* browser) {
  if (!browser || !browser->GetWindow()) {
    return;
  }

  views::Widget* parent_widget = views::Widget::GetWidgetForNativeWindow(
      browser->GetWindow()->GetNativeWindow());
  if (!parent_widget) {
    return;
  }

  auto widget = std::make_unique<views::Widget>();
  views::Widget::InitParams params(
      views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET,
      views::Widget::InitParams::TYPE_POPUP);
  params.SetParent(parent_widget);
  params.name = "LuxxleClearDataOverlay";
  params.accept_events = false;
  params.activatable = views::Widget::InitParams::Activatable::kNo;
  params.shadow_type = views::Widget::InitParams::ShadowType::kNone;
  params.bounds = parent_widget->GetWindowBoundsInScreen();
  widget->Init(std::move(params));
  auto overlay = std::make_unique<LuxxleClearDataOverlayView>(
      GetNextLuxxleClearAnimationStyle());
  LuxxleClearDataOverlayView* overlay_raw = overlay.get();
  std::unique_ptr<views::View> overlay_view = std::move(overlay);
  widget->SetContentsView(std::move(overlay_view));
  widget->Show();
  overlay_raw->Start();
  widget.release();
}

}  // namespace

class LuxxleDeleteDataBubble : public views::BubbleDialogDelegate {
 public:
  LuxxleDeleteDataBubble(views::View* anchor_view,
                         BrowserWindowInterface* browser_window_interface)
      : BubbleDialogDelegate(anchor_view, views::BubbleBorder::TOP_RIGHT),
        browser_window_interface_(browser_window_interface),
        weak_ptr_factory_(this) {
    SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
    SetShowCloseButton(false);
    set_close_on_deactivate(true);
    set_fixed_width(kLuxxleDeleteBubbleWidth);

    contents_view_ = SetContentsView(std::make_unique<views::View>());
    auto* layout =
        contents_view_->SetLayoutManager(std::make_unique<views::FlexLayout>());
    layout->SetOrientation(views::LayoutOrientation::kVertical);
    layout->SetCollapseMargins(true);
    layout->SetIgnoreDefaultMainAxisMargins(true);

    const int vertical_spacing =
        views::LayoutProvider::Get()->GetDistanceMetric(
            views::DISTANCE_RELATED_CONTROL_VERTICAL);
    contents_view_->SetProperty(views::kMarginsKey,
                                gfx::Insets::VH(vertical_spacing, 0));

    AddPrivateWindowRow();
    contents_view_->AddChildView(std::make_unique<views::Separator>());
    AddClearPreview();
    AddClearSettingsRow();
    contents_view_->AddChildView(std::make_unique<views::Separator>());
    AddProtectedSitesRow();
    AddFooterButtons();
  }

  LuxxleDeleteDataBubble(const LuxxleDeleteDataBubble&) = delete;
  LuxxleDeleteDataBubble& operator=(const LuxxleDeleteDataBubble&) = delete;
  ~LuxxleDeleteDataBubble() override = default;

 private:
  Profile* profile() const {
    return browser_window_interface_ ? browser_window_interface_->GetProfile()
                                     : nullptr;
  }

  BrowserWindowInterface* browser() const {
    return browser_window_interface_;
  }

  browsing_data::TimePeriod GetTimePeriod() const {
    Profile* current_profile = profile();
    if (!current_profile) {
      return browsing_data::TimePeriod::LAST_HOUR;
    }
    return static_cast<browsing_data::TimePeriod>(
        current_profile->GetPrefs()->GetInteger(
            browsing_data::prefs::kDeleteTimePeriod));
  }

  std::vector<std::u16string> GetSelectedDataTypes() const {
    std::vector<std::u16string> selected_types;
    Profile* current_profile = profile();
    if (!current_profile) {
      return selected_types;
    }

    PrefService* prefs = current_profile->GetPrefs();
    if (prefs->GetBoolean(prefs::kAllowDeletingBrowserHistory) &&
        prefs->GetBoolean(browsing_data::prefs::kDeleteBrowsingHistory)) {
      selected_types.push_back(u"browsing history");
    }
    if (prefs->GetBoolean(browsing_data::prefs::kDeleteCookies)) {
      selected_types.push_back(u"cookies and site data");
    }
    if (prefs->GetBoolean(browsing_data::prefs::kDeleteCache)) {
      selected_types.push_back(u"cached files");
    }
    return selected_types;
  }

  void AddPrivateWindowRow() {
    auto private_window_button = std::make_unique<HoverButton>(
        base::BindRepeating(&LuxxleDeleteDataBubble::OnOpenPrivateWindowPressed,
                            base::Unretained(this)),
        CreateLuxxleDeleteBubbleIcon(kLeoWindowTabPrivateIcon),
        u"Open New Private Window",
        u"Browse in an isolated window that does not save new history.");
    StyleLuxxleDeleteHoverRow(private_window_button.get());
    contents_view_->AddChildView(std::move(private_window_button));
  }

  void AddClearPreview() {
    std::unique_ptr<views::View> preview_view =
        std::make_unique<LuxxleDeleteDataPreviewView>();
    contents_view_->AddChildView(std::move(preview_view));

    auto title = std::make_unique<views::Label>(
        u"Preview and Clear Data", views::style::CONTEXT_DIALOG_BODY_TEXT,
        views::style::STYLE_EMPHASIZED);
    title->SetHorizontalAlignment(gfx::ALIGN_CENTER);
    contents_view_->AddChildView(std::move(title));

    const int tab_count =
        browser_window_interface_ &&
                browser_window_interface_->GetTabStripModel()
            ? browser_window_interface_->GetTabStripModel()->count()
            : 0;
    auto summary = std::make_unique<views::Label>(
        base::StrCat(
            {u"Will clear ", JoinLuxxleDeleteDataTypes(GetSelectedDataTypes()),
             u" from the ", GetLuxxleDeleteTimePeriodLabel(GetTimePeriod()),
             u". Open tabs: ", base::NumberToString16(tab_count),
             u". Open tabs stay open. Luxxle cookies and site data are kept."}),
        views::style::CONTEXT_DIALOG_BODY_TEXT, views::style::STYLE_SECONDARY);
    summary->SetHorizontalAlignment(gfx::ALIGN_CENTER);
    summary->SetMultiLine(true);
    summary->SizeToFit(kLuxxleDeleteBubbleWidth - 48);
    summary->SetProperty(views::kMarginsKey, gfx::Insets::TLBR(4, 24, 16, 24));
    contents_view_->AddChildView(std::move(summary));
  }

  void AddProtectedSitesRow() {
    auto manage_button = std::make_unique<views::MdTextButton>(
        base::BindRepeating(
            &LuxxleDeleteDataBubble::OnManageProtectedSitesPressed,
            base::Unretained(this)),
        u"Manage");
    manage_button->SetStyle(ui::ButtonStyle::kTonal);

    auto protected_sites_button = std::make_unique<HoverButton>(
        base::BindRepeating(
            &LuxxleDeleteDataBubble::OnManageProtectedSitesPressed,
            base::Unretained(this)),
        CreateLuxxleDeleteBubbleIcon(kLeoShieldDoneIcon), u"Luxxle data is kept",
        u"Manage Luxxle cookies and site data separately.",
        std::move(manage_button));
    StyleLuxxleDeleteHoverRow(protected_sites_button.get());
    contents_view_->AddChildView(std::move(protected_sites_button));
  }

  void AddClearSettingsRow() {
    auto settings_button = std::make_unique<HoverButton>(
        base::BindRepeating(&LuxxleDeleteDataBubble::OnClearSettingsPressed,
                            base::Unretained(this)),
        CreateLuxxleDeleteBubbleIcon(kLeoSettingsIcon), u"Delete data settings",
        u"Choose the time range and data types used by this button.");
    StyleLuxxleDeleteHoverRow(settings_button.get());
    contents_view_->AddChildView(std::move(settings_button));
  }

  void AddFooterButtons() {
    auto footer = std::make_unique<views::View>();
    footer->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(16, 16),
        8));

    clear_button_ = footer->AddChildView(std::make_unique<views::MdTextButton>(
        base::BindRepeating(&LuxxleDeleteDataBubble::OnClearPressed,
                            base::Unretained(this)),
        u"Clear"));
    clear_button_->SetStyle(ui::ButtonStyle::kProminent);
    clear_button_->SetPreferredSize(gfx::Size(138, 32));

    cancel_button_ = footer->AddChildView(std::make_unique<views::MdTextButton>(
        base::BindRepeating(&LuxxleDeleteDataBubble::OnCancelPressed,
                            base::Unretained(this)),
        u"Cancel"));
    cancel_button_->SetStyle(ui::ButtonStyle::kTonal);
    cancel_button_->SetPreferredSize(gfx::Size(138, 32));

    contents_view_->AddChildView(std::move(footer));
  }

  void OnOpenPrivateWindowPressed() {
    Profile* current_profile = profile();
    if (!current_profile) {
      return;
    }
    chrome::NewIncognitoWindow(current_profile);
    if (GetWidget()) {
      GetWidget()->Close();
    }
  }

  void OnManageProtectedSitesPressed() {
    BrowserWindowInterface* current_browser = browser();
    if (current_browser) {
      chrome::ShowSiteSettings(current_browser, GURL("https://luxxle.com/"));
    }
    if (GetWidget()) {
      GetWidget()->Close();
    }
  }

  void OnClearSettingsPressed() {
    BrowserWindowInterface* current_browser = browser();
    if (current_browser) {
      chrome::ShowClearBrowsingDataDialog(current_browser);
    }
    if (GetWidget()) {
      GetWidget()->Close();
    }
  }

  void OnClearPressed() {
    if (is_clearing_) {
      return;
    }

    Profile* current_profile = profile();
    BrowserWindowInterface* current_browser = browser();
    if (!current_profile || !current_browser) {
      return;
    }

    is_clearing_ = true;
    if (clear_button_) {
      clear_button_->SetEnabled(false);
    }
    if (cancel_button_) {
      cancel_button_->SetEnabled(false);
    }

    ShowLuxxleClearDataOverlay(current_browser);

    PrefService* prefs = current_profile->GetPrefs();
    uint64_t remove_mask = 0;
    uint64_t origin_mask = 0;
    if (prefs->GetBoolean(prefs::kAllowDeletingBrowserHistory) &&
        prefs->GetBoolean(browsing_data::prefs::kDeleteBrowsingHistory)) {
      remove_mask |= chrome_browsing_data_remover::DATA_TYPE_HISTORY;
    }
    if (prefs->GetBoolean(browsing_data::prefs::kDeleteCookies)) {
      remove_mask |= chrome_browsing_data_remover::DATA_TYPE_SITE_DATA;
      origin_mask |= content::BrowsingDataRemover::ORIGIN_TYPE_UNPROTECTED_WEB;
    }
    if (prefs->GetBoolean(browsing_data::prefs::kDeleteCache)) {
      remove_mask |= content::BrowsingDataRemover::DATA_TYPE_CACHE;
    }

    if (!remove_mask) {
      OnClearFinished(/*failed_data_types=*/0);
      return;
    }

    browsing_data_important_sites_util::Remove(
        remove_mask, origin_mask, GetTimePeriod(),
        luxxle::CreateDeleteDataFilter(),
        current_profile->GetBrowsingDataRemover(),
        base::BindOnce(&LuxxleDeleteDataBubble::OnClearFinished,
                       weak_ptr_factory_.GetWeakPtr()));
  }

  void OnClearFinished(uint64_t failed_data_types) {
    if (GetWidget()) {
      GetWidget()->Close();
    }
  }

  void OnCancelPressed() {
    if (GetWidget()) {
      GetWidget()->CloseWithReason(
          views::Widget::ClosedReason::kCloseButtonClicked);
    }
  }

  raw_ptr<BrowserWindowInterface> browser_window_interface_ = nullptr;
  raw_ptr<views::View> contents_view_ = nullptr;
  raw_ptr<views::MdTextButton> clear_button_ = nullptr;
  raw_ptr<views::MdTextButton> cancel_button_ = nullptr;
  bool is_clearing_ = false;
  base::WeakPtrFactory<LuxxleDeleteDataBubble> weak_ptr_factory_;
};

TabStripActionContainer::TabStripNudgeAnimationSession::
    TabStripNudgeAnimationSession(TabStripNudgeButton* button,
                                  TabStripActionContainer* container,
                                  AnimationSessionType session_type,
                                  base::OnceCallback<void()> on_animation_ended,
                                  bool is_opacity_animated)
    : button_(button),
      container_(container),
      expansion_animation_(container),
      opacity_animation_(container),
      session_type_(session_type),
      on_animation_ended_(std::move(on_animation_ended)),
      is_opacity_animated_(is_opacity_animated),
      is_executing_show_or_hide_(false) {
  if (session_type_ == AnimationSessionType::kHide) {
    expansion_animation_.Reset(1);
    if (is_opacity_animated) {
      opacity_animation_.Reset(1);
    }
  }
}

TabStripActionContainer::TabStripNudgeAnimationSession::
    ~TabStripNudgeAnimationSession() = default;

void TabStripActionContainer::TabStripNudgeAnimationSession::
    ApplyAnimationValue(const gfx::Animation* animation) {
  float value = animation->GetCurrentValue();
  if (animation == &expansion_animation_) {
    button_->SetWidthFactor(value);
  } else if (animation == &opacity_animation_) {
    button_->SetOpacity(value);
  }
}

void TabStripActionContainer::TabStripNudgeAnimationSession::MarkAnimationDone(
    const gfx::Animation* animation) {
  if (animation == &expansion_animation_) {
    expansion_animation_done_ = true;
  } else {
    opacity_animation_done_ = true;
  }

  const bool opacity_animation_not_running =
      opacity_animation_done_ || !is_opacity_animated_;

  if (expansion_animation_done_ && opacity_animation_not_running) {
    if (on_animation_ended_) {
      if (is_executing_show_or_hide_) {
        base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
            FROM_HERE, std::move(on_animation_ended_));
      } else {
        std::move(on_animation_ended_).Run();
      }
    }
  }
}

void TabStripActionContainer::TabStripNudgeAnimationSession::Start() {
  if (session_type_ ==
      TabStripNudgeAnimationSession::AnimationSessionType::kShow) {
    Show();
  } else {
    Hide();
  }
}

void TabStripActionContainer::TabStripNudgeAnimationSession::
    ResetExpansionAnimationForTesting(double value) {
  expansion_animation_.Reset(value);
}

void TabStripActionContainer::TabStripNudgeAnimationSession::
    ResetOpacityAnimationForTesting(double value) {
  if (is_opacity_animated_) {
    if (opacity_animation_delay_timer_.IsRunning()) {
      opacity_animation_delay_timer_.FireNow();
    }
  }

  if (is_opacity_animated_) {
    opacity_animation_.Reset(value);
  }
}

void TabStripActionContainer::TabStripNudgeAnimationSession::Hide() {
  base::AutoReset<bool> resetter(&is_executing_show_or_hide_, true);
  // Animate and hide existing chip.
  if (session_type_ ==
      TabStripNudgeAnimationSession::AnimationSessionType::kShow) {
    if (is_opacity_animated_ && opacity_animation_delay_timer_.IsRunning()) {
      opacity_animation_delay_timer_.FireNow();
    }
    session_type_ = TabStripNudgeAnimationSession::AnimationSessionType::kHide;
  }

  expansion_animation_.SetTweenType(gfx::Tween::Type::ACCEL_20_DECEL_100);

  expansion_animation_.SetSlideDuration(
      GetAnimationDuration(kExpansionOutDuration));
  expansion_animation_.Hide();

  if (is_opacity_animated_) {
    opacity_animation_.SetTweenType(gfx::Tween::Type::LINEAR);
    opacity_animation_.SetSlideDuration(
        GetAnimationDuration(kOpacityOutDuration));
    opacity_animation_.Hide();
  }
}

base::TimeDelta
TabStripActionContainer::TabStripNudgeAnimationSession::GetAnimationDuration(
    base::TimeDelta duration) {
  return gfx::Animation::ShouldRenderRichAnimation() ? duration
                                                     : base::TimeDelta();
}

void TabStripActionContainer::TabStripNudgeAnimationSession::
    ShowOpacityAnimation() {
  opacity_animation_.Show();
}

void TabStripActionContainer::TabStripNudgeAnimationSession::Show() {
  base::AutoReset<bool> resetter(&is_executing_show_or_hide_, true);
  expansion_animation_.SetTweenType(gfx::Tween::Type::ACCEL_20_DECEL_100);
  if (is_opacity_animated_) {
    opacity_animation_.SetTweenType(gfx::Tween::Type::LINEAR);
  }
  expansion_animation_.SetSlideDuration(
      GetAnimationDuration(kExpansionInDuration));
  expansion_animation_.Show();

  if (is_opacity_animated_) {
    opacity_animation_.SetSlideDuration(
        GetAnimationDuration(kOpacityInDuration));

    const base::TimeDelta delay = GetAnimationDuration(kOpacityDelay);
    opacity_animation_delay_timer_.Start(
        FROM_HERE, delay, this,
        &TabStripActionContainer::TabStripNudgeAnimationSession::
            ShowOpacityAnimation);
  }
}

TabStripActionContainer::TabStripActionContainer(
    BrowserWindowInterface* browser_window_interface)
    : AnimationDelegateViews(this),
      locked_expansion_view_(this),
      browser_window_interface_(browser_window_interface) {
  SetProperty(views::kElementIdentifierKey, kTabStripActionContainerElementId);

  mouse_watcher_ = std::make_unique<views::MouseWatcher>(
      std::make_unique<views::MouseWatcherViewHost>(locked_expansion_view_,
                                                    gfx::Insets()),
      this);

  if (!browser_window_interface_->GetProfile()->IsOffTheRecord()) {
    luxchat_button_ = AddChildView(CreateLuxChatButton());
    delete_data_button_ = AddChildView(CreateDeleteDataButton());
  }

  if (glic::GlicEnabling::IsProfileEligible(
          browser_window_interface_->GetProfile()) &&
      !base::FeatureList::IsEnabled(
          features::kGlicHorizontalTabToolbarButton)) {
    if (base::FeatureList::IsEnabled(features::kGlicActorUi) &&
        features::kGlicActorUiTaskIcon.Get()) {
      glic_actor_button_container_ =
          AddChildView(CreateGlicActorButtonContainer());
      glic_actor_task_icon_ =
          glic_actor_button_container_->AddChildView(CreateGlicActorTaskIcon());
      UpdateGlicActorVisibility(false);
      glic_actor_button_container_->SetVisible(false);
    }
    glic_button_ = AddChildView(CreateGlicButton());
  }

  if (glic::GlicEnabling::IsProfileEligible(
          browser_window_interface_->GetProfile())) {
#if !BUILDFLAG(IS_MAC)
    auto* const separator = AddChildView(std::make_unique<FrameSeparator>());
    separator->SetBorderRadius(TabStyle::Get()->GetSeparatorCornerRadius());
    separator->SetPreferredSize(TabStyle::Get()->GetSeparatorSize());
    separator->SetColorId(kColorTabDividerFrameActive);
    separator->SetInactiveColorId(kColorTabDividerFrameInactive);

    gfx::Insets margin;
    margin.set_left_right(kLargeSpaceBetweenSeparatorLeft,
                          kLargeSpaceBetweenSeparatorRight);

    separator->SetProperty(views::kMarginsKey, margin);

    separator_ = separator;
    UpdateSeparatorVisibility();
#endif  // !BUILDFLAG(IS_MAC)
  }

  SetLayoutManager(std::make_unique<views::FlexLayout>())
      ->SetOrientation(views::LayoutOrientation::kHorizontal)
      .SetMainAxisAlignment(views::LayoutAlignment::kStart)
      .SetCrossAxisAlignment(views::LayoutAlignment::kCenter)
      .SetCollapseMargins(false);

  if (auto* glic_split_button_controller =
          glic::GlicSplitButtonController::From(browser_window_interface)) {
    glic_split_button_controller_ = glic_split_button_controller->GetWeakPtr();
    glic_split_button_controller_->SetHorizontalTabsDelegate(this);
  }
}

TabStripActionContainer::~TabStripActionContainer() {
  if (scoped_tab_strip_modal_ui_) {
    scoped_tab_strip_modal_ui_.reset();
  }
  if (glic_split_button_controller_) {
    glic_split_button_controller_->SetHorizontalTabsDelegate(nullptr);
  }
}

std::unique_ptr<TabStripControlButton>
TabStripActionContainer::CreateDeleteDataButton() {
  auto button = std::make_unique<TabStripControlButton>(
      browser_window_interface_,
      base::BindRepeating(&TabStripActionContainer::OnDeleteDataButtonClicked,
                          base::Unretained(this)),
      kLeoTrashIcon, Edge::kNone, Edge::kNone);
  button->SetProperty(views::kElementIdentifierKey,
                      kLuxxleDeleteDataButtonElementId);
  button->SetTooltipText(u"Delete browsing data");
  button->GetViewAccessibility().SetName(u"Delete browsing data");
  button->SetFocusBehavior(views::View::FocusBehavior::ACCESSIBLE_ONLY);
  button->SetForegroundFrameActiveColorId(
      kColorTabSearchButtonCRForegroundFrameActive);
  button->SetForegroundFrameInactiveColorId(
      kColorTabSearchButtonCRForegroundFrameInactive);
  button->SetBackgroundFrameActiveColorId(
      kColorNewTabButtonCRBackgroundFrameActive);
  button->SetBackgroundFrameInactiveColorId(
      kColorNewTabButtonCRBackgroundFrameInactive);
  button->SetPaintBackgroundTransparent(true);
  button->SetProperty(views::kMarginsKey, gfx::Insets().set_left(6));
  button->SetProperty(views::kCrossAxisAlignmentKey,
                      views::LayoutAlignment::kCenter);
  return button;
}

std::unique_ptr<TabStripNudgeButton>
TabStripActionContainer::CreateLuxChatButton() {
  auto button = std::make_unique<TabStripNudgeButton>(
      browser_window_interface_,
      base::BindRepeating(&TabStripActionContainer::OnLuxChatButtonClicked,
                          base::Unretained(this)),
      views::Button::PressedCallback(), u"Ask LuxChat", kLuxChatButtonElementId,
      Edge::kNone, omnibox::kLuxChatSparkleIcon,
      /*show_close_button=*/false);
  button->SetTooltipText(u"Ask LuxChat");
  button->GetViewAccessibility().SetName(u"Ask LuxChat");
  button->SetWidthFactor(1.0f);
  button->SetFocusBehavior(views::View::FocusBehavior::ACCESSIBLE_ONLY);
  button->SetProperty(views::kCrossAxisAlignmentKey,
                      views::LayoutAlignment::kCenter);
  return button;
}

void TabStripActionContainer::AddedToWidget() {
  views::View::AddedToWidget();
  if (glic_split_button_controller_ &&
      glic_split_button_controller_->actor_nudge_controller()) {
    glic_split_button_controller_->actor_nudge_controller()
        ->UpdateCurrentActorNudgeState();
  }
}

void TabStripActionContainer::MouseMovedOutOfHost() {
  SetLockedExpansionMode(LockedExpansionMode::kNone, nullptr);
}

void TabStripActionContainer::OnDeleteDataButtonClicked() {
  BrowserWindowInterface* browser_window_interface = browser_window_interface_;
  if (!browser_window_interface ||
      browser_window_interface->GetProfile()->IsOffTheRecord()) {
    return;
  }

  views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::make_unique<LuxxleDeleteDataBubble>(delete_data_button_,
                                             browser_window_interface),
      views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET)
      ->Show();
}

void TabStripActionContainer::OnLuxChatButtonClicked() {
  BrowserWindowInterface* browser_window_interface = browser_window_interface_;
  if (!browser_window_interface ||
      browser_window_interface->GetProfile()->IsOffTheRecord()) {
    return;
  }

  auto* lux_chat_service = lux_chat::LuxChatKeyedServiceFactory::GetForProfile(
      browser_window_interface->GetProfile());
  if (lux_chat_service) {
    lux_chat_service->OpenPanel(browser_window_interface);
  }
}

void TabStripActionContainer::OnTriggerGlicNudgeUI(glic::NudgeParams params) {
  if (GetIsShowingGlicActorTaskIconNudge()) {
    return;
  }

  if (!glic_button_) {
    return;
  }

  if (!params.label.empty()) {
    glic_button_->SetNudgeLabel(std::move(params.label));
    if (!glic_button_->GetIsShowingNudge()) {
      ShowTabStripNudge(glic_button_);
    }
  }
}

void TabStripActionContainer::OnHideGlicNudgeUI() {
  if (glic_button_) {
    HideTabStripNudge(glic_button_);
  }
}

bool TabStripActionContainer::GetIsShowingGlicNudge() {
  return glic_button_ && glic_button_->GetIsShowingNudge();
}

void TabStripActionContainer::SetGlicShowState(bool show) {
  if (glic_button_) {
    UpdateGlicButtonVisibility(show);
  }
  UpdateSeparatorVisibility();
}

void TabStripActionContainer::SetGlicPanelIsOpen(bool open) {
  if (!glic_button_) {
    return;
  }

  glic_button_->SetGlicPanelIsOpen(open);
}

void TabStripActionContainer::ShowGlicActorTaskIcon() {
  if (!glic_button_ || !glic_actor_task_icon_ ||
      !glic_actor_button_container_) {
    return;
  }

  // If the nudge is showing (ex: previous state was CheckTasks), hide the
  // nudge.
  if (glic_actor_task_icon_->GetIsShowingNudge()) {
    HideTabStripNudge(glic_actor_task_icon_);
    return;
  }
  glic_button_ =
      glic_actor_button_container_->InsertGlicButton(glic_button_.get());
  UpdateGlicActorVisibility(true);
  UpdateGlicButtonVisibility(true);
  glic_button_->Collapse();
  glic_button_->SetSplitButtonCornerStyling();
  UpdateGlicActorButtonContainerBorders();

  // If in entry mode, attempt to animate the icon's appearance. If the tab
  // strip is blocked (e.g. by another nudge), skip the entrance animation and
  // jump straight to the nudge state to ensure the icon is visible.
  if (glic_actor_task_icon_->GetAnimationMode() ==
      TaskIconAnimationMode::kEntry) {
    if (browser_window_interface_->GetTabStripModel()->CanShowModalUI()) {
      scoped_tab_strip_modal_ui_ =
          browser_window_interface_->GetTabStripModel()->ShowModalUI();

      animation_session_ = std::make_unique<TabStripNudgeAnimationSession>(
          glic_actor_task_icon_, this,
          TabStripNudgeAnimationSession::AnimationSessionType::kShow,
          base::BindOnce(&TabStripActionContainer::OnAnimationSessionEnded,
                         weak_factory_.GetWeakPtr()),
          /*is_opacity_animated=*/false);
      animation_session_->Start();
    } else {
      glic_actor_task_icon_->SetAnimationMode(TaskIconAnimationMode::kNudge);
    }
  }
}

void TabStripActionContainer::HideGlicActorTaskIcon() {
  if (!glic_actor_task_icon_) {
    return;
  }

  // If it's already hidden, do nothing.
  if (!glic_actor_task_icon_->GetVisible()) {
    return;
  }
  glic_actor_task_icon_->SetIsShowingNudge(false);
  glic_actor_task_icon_->SetAnimationMode(TaskIconAnimationMode::kEntry);
  if (browser_window_interface_->GetTabStripModel()->CanShowModalUI()) {
    scoped_tab_strip_modal_ui_ =
        browser_window_interface_->GetTabStripModel()->ShowModalUI();

    animation_session_ = std::make_unique<TabStripNudgeAnimationSession>(
        glic_actor_task_icon_, this,
        TabStripNudgeAnimationSession::AnimationSessionType::kHide,
        base::BindOnce(&TabStripActionContainer::OnAnimationSessionEnded,
                       weak_factory_.GetWeakPtr()),
        /*is_opacity_animated=*/false);
    animation_session_->Start();
    return;
  }
  // If animation isn't possible, snap hide immediately.
  FinalizeHideGlicActorTaskIcon();
}

bool TabStripActionContainer::GetIsShowingGlicActorTaskIconNudge() {
  return glic_actor_task_icon_ && glic_actor_task_icon_->GetIsShowingNudge();
}

views::FlexLayoutView* TabStripActionContainer::glic_actor_button_container() {
  return glic_actor_button_container_;
}

void TabStripActionContainer::SetGlicActorNudgeLabel(
    const std::u16string& nudge_label) {
  if (!glic_actor_task_icon_) {
    return;
  }
  glic_actor_task_icon_->ShowNudgeLabel(nudge_label);
}

void TabStripActionContainer::TriggerGlicActorNudge(
    const std::u16string& nudge_label) {
  if (!glic_button_ || !glic_actor_task_icon_) {
    return;
  }

  if (GetIsShowingGlicNudge()) {
    // If the glic button is showing, start the hide animation in parallel to
    // the show actor nudge animation.
    HideTabStripNudge(glic_button_);
    OnGlicButtonAnimationEnded();
  }
  ShowGlicActorNudge(nudge_label);
}

void TabStripActionContainer::SetGlicActorNudgePressedState(bool pressed) {
  if (!glic_actor_task_icon_) {
    return;
  }
  glic_actor_task_icon_->SetPressedState(pressed);
}

void TabStripActionContainer::ShowActorTaskListBubble() {
  if (!glic_actor_task_icon_) {
    return;
  }
  if (!actor_task_list_bubble_) {
    Profile* profile = browser_window_interface_->GetProfile();
    auto* manager = glic::LegacyGlicActivityManager::Get(profile);
    auto* controller =
        ActorTaskListBubbleController::From(browser_window_interface_);
    if (manager && controller) {
      actor_task_list_bubble_ = std::make_unique<ActorTaskListBubble>(
          profile, browser_window_interface_,
          manager->actor_task_list_bubble_rows(),
          base::BindRepeating(&ActorTaskListBubbleController::OnTaskRowClicked,
                              base::Unretained(controller)));
    }
  }
  if (actor_task_list_bubble_) {
    actor_task_list_bubble_->Show(glic_actor_task_icon_);
  }
}

void TabStripActionContainer::CloseActorTaskListBubble() {
  if (actor_task_list_bubble_) {
    actor_task_list_bubble_->Close();
  }
}

bool TabStripActionContainer::IsActorTaskListBubbleShowing() {
  return actor_task_list_bubble_ && actor_task_list_bubble_->IsShowing();
}

void TabStripActionContainer::ShowGlicActorNudge(
    const std::u16string& nudge_label) {
  if (!glic_button_ || !glic_actor_task_icon_) {
    return;
  }
  // Start animation for minimizing the glic button.
  glic_button_->Collapse();
  ShowGlicActorTaskIcon();
  glic_actor_task_icon_->ShowNudgeLabel(nudge_label);
  ShowTabStripNudge(glic_actor_task_icon_);
}

void TabStripActionContainer::UpdateButtonBorders(
    const gfx::Insets border_insets) {
  border_insets_ = border_insets;

  if (delete_data_button_) {
    delete_data_button_->SetBorder(views::CreateEmptyBorder(border_insets));
  }
  if (luxchat_button_) {
    luxchat_button_->SetBorder(views::CreateEmptyBorder(border_insets));
  }

  if (glic_button_) {
    UpdateGlicActorButtonContainerBorders();
  }
}

void TabStripActionContainer::ShowTabStripNudge(TabStripNudgeButton* button) {
  if (locked_expansion_view_->IsMouseHovered()) {
    SetLockedExpansionMode(LockedExpansionMode::kWillShow, button);
  }
  if (locked_expansion_mode_ == LockedExpansionMode::kNone) {
    ExecuteShowTabStripNudge(button);
  }
}

void TabStripActionContainer::HideTabStripNudge(TabStripNudgeButton* button) {
  if (locked_expansion_view_->IsMouseHovered()) {
    SetLockedExpansionMode(LockedExpansionMode::kWillHide, button);
  }
  if (locked_expansion_mode_ == LockedExpansionMode::kNone) {
    ExecuteHideTabStripNudge(button);
  }
}

void TabStripActionContainer::SetLockedExpansionMode(
    LockedExpansionMode mode,
    TabStripNudgeButton* button) {
  if (mode == LockedExpansionMode::kNone) {
    if (locked_expansion_mode_ == LockedExpansionMode::kWillShow) {
      ExecuteShowTabStripNudge(locked_expansion_button_);
    } else if (locked_expansion_mode_ == LockedExpansionMode::kWillHide) {
      ExecuteHideTabStripNudge(locked_expansion_button_);
    }
    locked_expansion_button_ = nullptr;
  } else {
    locked_expansion_button_ = button;
    mouse_watcher_->Start(GetWidget()->GetNativeWindow());
  }
  locked_expansion_mode_ = mode;
}

std::unique_ptr<glic::TabStripGlicButton>
TabStripActionContainer::CreateGlicButton() {
  glic::GlicKeyedService* service =
      glic::GlicKeyedService::Get(browser_window_interface_->GetProfile());
  // TODO(b/512097288): Use IsPanelShowingForBrowser() instead of
  // IsAnyPanelShowing() to avoid state leakage across windows.
  // Also, refactor this so only one class is responsible for setting the
  // tooltip.
  std::u16string tooltip_text = l10n_util::GetStringUTF16(
      service->instance_coordinator().IsAnyPanelShowing()
          ? IDS_GLIC_TAB_STRIP_BUTTON_TOOLTIP_CLOSE
          : IDS_GLIC_TAB_STRIP_BUTTON_TOOLTIP);
  std::unique_ptr<glic::TabStripGlicButton> glic_button =
      std::make_unique<glic::TabStripGlicButton>(
          browser_window_interface_,
          base::BindRepeating(
              &TabStripActionContainer::OnGlicButtonAnimationEnded,
              base::Unretained(this)),
          tooltip_text,
          base::BindRepeating(&TabStripActionContainer::OnGlicButtonClicked,
                              base::Unretained(this)),
          base::BindRepeating(&TabStripActionContainer::OnGlicButtonDismissed,
                              base::Unretained(this)));

  glic_button->SetProperty(views::kCrossAxisAlignmentKey,
                           views::LayoutAlignment::kCenter);

  return glic_button;
}

void TabStripActionContainer::OnGlicButtonClicked() {
  glic::GlicSplitButtonController::From(browser_window_interface_)
      ->OnGlicButtonClicked();

  ExecuteHideTabStripNudge(glic_button_);
  // Reset state manually since there wont be a mouse up event as the animation
  // moves the button out of the way.
  glic_button_->SetState(views::Button::ButtonState::STATE_NORMAL);
}

void TabStripActionContainer::OnGlicButtonDismissed() {
  CHECK(glic_split_button_controller_);
  glic::GlicNudgeController* nudge_controller =
      glic_split_button_controller_->nudge_controller();
  CHECK(nudge_controller);
  nudge_controller->OnNudgeActivity(glic::GlicNudgeActivity::kNudgeDismissed);

  // Force hide the button when pressed, bypassing locked expansion mode.
  ExecuteHideTabStripNudge(glic_button_);
}

void TabStripActionContainer::OnGlicButtonAnimationEnded() {
  if (!glic_button_->GetIsShowingNudge()) {
    scoped_tab_strip_modal_ui_.reset();

    if (locked_expansion_button_) {
      locked_expansion_button_->SetIsShowingNudge(false);
    }
  }
}

std::unique_ptr<glic::TabStripGlicActorTaskIcon>
TabStripActionContainer::CreateGlicActorTaskIcon() {
  std::unique_ptr<glic::TabStripGlicActorTaskIcon> glic_actor_task_icon =
      std::make_unique<glic::TabStripGlicActorTaskIcon>(
          browser_window_interface_,
          base::BindRepeating(
              &TabStripActionContainer::OnGlicActorTaskIconClicked,
              base::Unretained(this)));

  // Add a MenuButtonController in order to keep the task icon pressed while the
  // bubble is visible.
  // LINT.IfChange(SetMenuButtonController)
  glic_actor_task_icon->SetButtonController(
      std::make_unique<views::MenuButtonController>(
          glic_actor_task_icon.get(),
          base::BindRepeating(
              &TabStripActionContainer::OnGlicActorTaskIconClicked,
              base::Unretained(this)),
          std::make_unique<views::Button::DefaultButtonControllerDelegate>(
              glic_actor_task_icon.get())));
  // LINT.ThenChange(//chrome/browser/ui/views/tabs/glic/tab_strip_glic_actor_task_icon.cc:UseMenuButtonController)

  glic_actor_task_icon->SetProperty(views::kCrossAxisAlignmentKey,
                                    views::LayoutAlignment::kCenter);

  return glic_actor_task_icon;
}

void TabStripActionContainer::OnGlicActorTaskIconClicked() {
  Profile* const profile = browser_window_interface_->GetProfile();
  auto* activity_manager = glic::LegacyGlicActivityManager::Get(profile);
  if (!activity_manager) {
    return;
  }

  // Only show the bubble if the button is not currently pressed. Clicking on
  // the pressed button should dismiss the nudge.
  if (!glic_actor_task_icon_->GetIsPressed()) {
    ActorTaskListBubbleController* controller =
        ActorTaskListBubbleController::From(browser_window_interface_);
    controller->ShowBubble(glic_actor_task_icon_);
  }

  auto current_task_nudge_state =
      activity_manager->GetCurrentActorTaskNudgeState();
  actor::ui::LogGlobalTaskIndicatorClick(current_task_nudge_state);
}

// TODO(crbug.com/431015299): Clean up when GlicButton and GlicActorTaskIcon
// have been combined.
std::unique_ptr<GlicAndActorButtonsContainer>
TabStripActionContainer::CreateGlicActorButtonContainer() {
  auto glic_actor_button_container =
      std::make_unique<GlicAndActorButtonsContainer>();

  // Should be hidden until a task starts.
  glic_actor_button_container->SetVisible(false);

  return glic_actor_button_container;
}

void TabStripActionContainer::UpdateGlicActorButtonContainerBorders() {
  CHECK(glic_button_);
  gfx::Insets glic_border;

  // Ensure buttons look vertically centered by making the top and bottom insets
  // match.
  gfx::Insets border_insets = border_insets_;
  int min_vertical_inset =
      std::min(border_insets.top(), border_insets.bottom());
  border_insets.set_top_bottom(min_vertical_inset, min_vertical_inset);

  // GlicActorTaskIcon will only ever be shown alongside the GlicButton.
  if (glic_actor_task_icon_ && glic_actor_task_icon_->IsDrawn()) {
    gfx::Insets task_icon_border;
    const gfx::Insets right_icon_border =
        gfx::Insets().set_left_right(0, kOutsideBorderAroundGlicButtons);
    const gfx::Insets left_icon_border = gfx::Insets().set_left_right(
        kOutsideBorderAroundGlicButtons, kInsideBorderAroundGlicButtons);
    task_icon_border = right_icon_border + border_insets;
    glic_border = left_icon_border + border_insets;
    glic_actor_task_icon_->SetBorder(
        views::CreateEmptyBorder(task_icon_border));
    // Force a background repaint to account for the new border insets.
    glic_actor_task_icon_->RefreshBackground();
  } else {
    // Reset GlicButton border if Task Icon is hidden.
    glic_border = gfx::Insets().set_left_right(border_insets.top(),
                                               border_insets.bottom()) +
                  border_insets;
  }
  glic_button_->SetBorder(views::CreateEmptyBorder(glic_border));
  // Force a background repaint to account for the new border insets.
  glic_button_->RefreshBackground();
}

void TabStripActionContainer::OnTabStripNudgeButtonTimeout(
    TabStripNudgeButton* button) {
  // Hide the button if not pressed. Use locked expansion mode to avoid
  // disrupting the user.
  HideTabStripNudge(button);
}

void TabStripActionContainer::AnimationCanceled(
    const gfx::Animation* animation) {
  AnimationEnded(animation);
}

void TabStripActionContainer::AnimationEnded(const gfx::Animation* animation) {
  animation_session_->ApplyAnimationValue(animation);
  animation_session_->MarkAnimationDone(animation);
  if (glic_button_) {
    glic_button_->OnAnimationEnded();
  }
}

void TabStripActionContainer::AnimationProgressed(
    const gfx::Animation* animation) {
  animation_session_->ApplyAnimationValue(animation);
}

void TabStripActionContainer::ExecuteShowTabStripNudge(
    TabStripNudgeButton* button) {
  bool can_show_modal_ui =
      browser_window_interface_->GetTabStripModel()->CanShowModalUI();
  // The tab strip might currently be animating a hide for this button. If we
  // receive a show request during this time, we allow it to interrupt the hide
  // animation so the button can re-expand immediately.
  if (!can_show_modal_ui && animation_session_ &&
      animation_session_->session_type() ==
          TabStripNudgeAnimationSession::AnimationSessionType::kHide &&
      animation_session_->button() == button) {
    can_show_modal_ui = true;
  }
  // The glic actor icon might currently be running its entrance animation. If
  // we receive a nudge request during this time, we allow it to interrupt the
  // entrance animation so the text can appear immediately alongside the icon.
  if (!can_show_modal_ui && animation_session_ &&
      animation_session_->button() == glic_actor_task_icon_ &&
      animation_session_->session_type() ==
          TabStripNudgeAnimationSession::AnimationSessionType::kShow &&
      glic_actor_task_icon_->GetAnimationMode() ==
          TaskIconAnimationMode::kEntry) {
    can_show_modal_ui = true;
  }
  if (!can_show_modal_ui) {
    return;
  }

  button->SetIsShowingNudge(true);

  // Only change the margins between the GlicButton and nudges that are NOT
  // coming from the GlicActorTaskIcon.
  if (glic_button_ && glic_button_->GetVisible() && button != glic_button_ &&
      button != glic_actor_task_icon_) {
    const int space_between_buttons = kLargeSpaceBetweenButtons;
    gfx::Insets margin;
    margin.set_right(space_between_buttons);
    button->SetProperty(views::kMarginsKey, margin);
  } else {
    // Reset the margins.
    button->SetProperty(views::kMarginsKey, gfx::Insets());
  }
  scoped_tab_strip_modal_ui_.reset();
  scoped_tab_strip_modal_ui_ =
      browser_window_interface_->GetTabStripModel()->ShowModalUI();

  if (!ButtonOwnsAnimation(button)) {
    animation_session_ = std::make_unique<TabStripNudgeAnimationSession>(
        button, this,
        TabStripNudgeAnimationSession::AnimationSessionType::kShow,
        base::BindOnce(&TabStripActionContainer::OnAnimationSessionEnded,
                       weak_factory_.GetWeakPtr()),
        (button != glic_button_ && button != glic_actor_task_icon_));
    animation_session_->Start();
  }
}

void TabStripActionContainer::ExecuteHideTabStripNudge(
    TabStripNudgeButton* button) {
  // Hide the current animation if the shown button is the same button. Do not
  // create a new animation session.
  if (animation_session_ &&
      animation_session_->session_type() ==
          TabStripNudgeAnimationSession::AnimationSessionType::kShow &&
      animation_session_->button() == button) {
    hide_tab_strip_nudge_timer_.Stop();
    animation_session_->Hide();
    return;
  }

  if (!button->GetVisible()) {
    return;
  }
  // Since the glic button is still visible in it's hidden state we need to have
  // a special case to query if it's in its Hide state.
  if (button == glic_button_ && button->GetWidthFactor() == 0.0 &&
      !ButtonOwnsAnimation(button)) {
    return;
  }
  const bool is_actor_nudge_mode = (button == glic_actor_task_icon_ &&
                                    glic_actor_task_icon_->GetAnimationMode() ==
                                        TaskIconAnimationMode::kNudge);
  // For actor icon in nudge mode, only animate if the nudge text is actually
  // showing.
  if (is_actor_nudge_mode && !button->GetIsShowingNudge()) {
    return;
  }
  // The actor icon nudge must keep the text for the animation duration so it
  // slides out visibly.
  if (!is_actor_nudge_mode) {
    button->SetIsShowingNudge(false);
  }

  // Reset the modal UI lock immediately when hiding starts, so that subsequent
  // show requests (e.g. from a quick selection change) aren't blocked by
  // CanAcquireLock checks.
  scoped_tab_strip_modal_ui_.reset();

  // Stop the timer since the chip might be getting hidden on user actions like
  // dismissal or click and not timeout.
  hide_tab_strip_nudge_timer_.Stop();
  if (!ButtonOwnsAnimation(button)) {
    animation_session_ = std::make_unique<TabStripNudgeAnimationSession>(
        button, this,
        TabStripNudgeAnimationSession::AnimationSessionType::kHide,
        base::BindOnce(&TabStripActionContainer::OnAnimationSessionEnded,
                       weak_factory_.GetWeakPtr()),
        (button != glic_button_ && button != glic_actor_task_icon_));
    animation_session_->Start();
  }
}

void TabStripActionContainer::OnAnimationSessionEnded() {
  // If the button went from shown -> hidden, unblock the tab strip from
  // showing other modal UIs.
  bool should_reset_modal_ui =
      (animation_session_ &&
       animation_session_->session_type() ==
           TabStripNudgeAnimationSession::AnimationSessionType::kHide);

  // Handle state transitions for the actor task icon, which uses two distinct
  // animation modes:
  // 1. kEntry: The icon animating into existence.
  // 2. kNudge: The label expanding/collapsing.
  if (animation_session_ &&
      animation_session_->button() == glic_actor_task_icon_) {
    const bool is_show =
        animation_session_->session_type() ==
        TabStripNudgeAnimationSession::AnimationSessionType::kShow;
    // Case 1: Entry Animation Finished -> Switch to Nudge Mode
    if (is_show && glic_actor_task_icon_->GetAnimationMode() ==
                       TaskIconAnimationMode::kEntry) {
      glic_actor_task_icon_->SetAnimationMode(TaskIconAnimationMode::kNudge);
      should_reset_modal_ui = true;
    } else if (!is_show && glic_actor_task_icon_->GetAnimationMode() ==
                               TaskIconAnimationMode::kNudge) {
      // Case 2: Nudge Collapse Finished -> Reset Text
      glic_actor_task_icon_->SetIsShowingNudge(false);
      glic_actor_task_icon_->SetTaskIconToDefault();
    } else if (!is_show && glic_actor_task_icon_->GetAnimationMode() ==
                               TaskIconAnimationMode::kEntry) {
      // Case 3: Exit Animation Finished (Hide + kEntry) -> Run Cleanup
      FinalizeHideGlicActorTaskIcon();
      should_reset_modal_ui = true;
    }
  }
  if (should_reset_modal_ui) {
    scoped_tab_strip_modal_ui_.reset();

    if (locked_expansion_button_) {
      locked_expansion_button_->SetIsShowingNudge(false);
    }
  }

  animation_session_.reset();
}

bool TabStripActionContainer::ButtonOwnsAnimation(
    const TabStripNudgeButton* button) const {
  return button == glic_button_;
}

void TabStripActionContainer::FinalizeHideGlicActorTaskIcon() {
  if (!glic_button_ || !glic_actor_task_icon_ ||
      !glic_actor_button_container_) {
    return;
  }
  // 1. Reset Nudge State
  if (glic_actor_task_icon_->GetIsShowingNudge()) {
    if (animation_session_ &&
        animation_session_->button() == glic_actor_task_icon_) {
      animation_session_.reset();
    }
    glic_actor_task_icon_->SetIsShowingNudge(false);
  }
  UpdateGlicActorVisibility(false);
  glic_actor_task_icon_->SetTaskIconToDefault();
  glic_button_ = AddChildView(std::move(glic_button_));
  glic_actor_button_container_->SetVisible(false);
  glic_button_->Expand();
  glic_button_->ResetSplitButtonCornerStyling();
  // Reset the animation mode for the next time the icon is shown.
  glic_actor_task_icon_->SetAnimationMode(TaskIconAnimationMode::kEntry);
  UpdateGlicActorButtonContainerBorders();
#if !BUILDFLAG(IS_MAC)
  // Re-add the separator so it's ordered after the GlicButton.
  separator_ = AddChildView(std::move(separator_));
  UpdateSeparatorVisibility();
#endif  // !BUILDFLAG(IS_MAC)
}

void TabStripActionContainer::UpdateGlicActorVisibility(bool should_show) {
  if (!glic_actor_task_icon_) {
    return;
  }

  bool is_glic_actor_visible =
      should_show &&
      !base::FeatureList::IsEnabled(features::kGlicHorizontalTabToolbarButton);

  glic_actor_task_icon_->SetVisible(is_glic_actor_visible);
}

void TabStripActionContainer::UpdateGlicButtonVisibility(bool should_show) {
  if (!glic_button_) {
    return;
  }

  bool is_glic_visible =
      should_show &&
      !base::FeatureList::IsEnabled(features::kGlicHorizontalTabToolbarButton);

  glic_button_->SetVisible(is_glic_visible);

  if (glic_actor_button_container_) {
    // glic_actor_button_container_ should only be visible at the same time as
    // glic_button_.
    glic_actor_button_container_->SetVisible(is_glic_visible);
  }
}

void TabStripActionContainer::UpdateSeparatorVisibility() {
  if (!separator_) {
    return;
  }

  const bool has_visible_button = glic_button_ && glic_button_->GetVisible();
  separator_->SetVisible(has_visible_button);
}

BEGIN_METADATA(TabStripActionContainer)
END_METADATA
