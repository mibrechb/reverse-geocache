#include "display.h"

#include <Wire.h>
#include <esp_system.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "app_config.h"

namespace {

constexpr int kDisplayWidth = 128;
constexpr int kDisplayHeight = 64;

constexpr int kCatX = 1;
constexpr int kCatY = 16;

constexpr int kBubbleX = 37;
constexpr int kBubbleY = 2;
constexpr int kBubbleWidth = 89;
constexpr int kBubbleHeight = 60;

constexpr int kTextX = 43;
constexpr int kTextY = 12;
constexpr int kTextRight = 122;
constexpr int kTextLineHeight = 8;
constexpr int kCharacterAdvance = 6;
constexpr int kSpaceAdvance = 4;

constexpr uint32_t kTalkingFrameDurationMs = 520;
constexpr uint32_t kIdleFrameDurationMs = 1500;
constexpr uint32_t kGpsFrameDurationMs = 1600;
constexpr uint32_t kGpsCharacterDelayMs = 58;
constexpr uint32_t kDialogueLeadInMs = 650;
constexpr uint32_t kContinueBounceMs = 650;
constexpr uint32_t kDialogueAutoAdvanceMs = 10000;
constexpr uint32_t kButtonDebounceMs = 12;

size_t DecodeUtf8(
    const char* text,
    size_t index,
    uint16_t* code_point) {
  const uint8_t first =
      static_cast<uint8_t>(text[index]);

  if (first < 0x80U) {
    *code_point = first;
    return 1;
  }

  const uint8_t second =
      static_cast<uint8_t>(text[index + 1]);

  if ((first & 0xE0U) == 0xC0U &&
      (second & 0xC0U) == 0x80U) {
    *code_point =
        static_cast<uint16_t>(
            ((first & 0x1FU) << 6) |
            (second & 0x3FU));
    return 2;
  }

  *code_point = '?';
  return 1;
}

size_t Utf8CharacterCount(const char* text) {
  size_t count = 0;
  size_t index = 0;

  while (text[index] != '\0') {
    uint16_t code_point = 0;
    index += DecodeUtf8(
        text,
        index,
        &code_point);
    ++count;
  }

  return count;
}

size_t CountWordCharacters(
    const char* text,
    size_t index) {
  size_t count = 0;

  while (text[index] != '\0' &&
         text[index] != ' ' &&
         text[index] != '\n') {
    uint16_t code_point = 0;
    index += DecodeUtf8(
        text,
        index,
        &code_point);
    ++count;
  }

  return count;
}

bool IsDisplayPixelSet(
    const uint8_t* buffer,
    int x,
    int y) {
  const size_t byte_index =
      static_cast<size_t>(x) +
      static_cast<size_t>(y / 8) *
          kDisplayWidth;

  const uint8_t mask =
      static_cast<uint8_t>(
          1U << (y & 7));

  return (buffer[byte_index] & mask) != 0U;
}

void PrintUtf8CodePoint(uint16_t code_point) {
  if (code_point < 0x80U) {
    Serial.write(static_cast<uint8_t>(code_point));
    return;
  }

  if (code_point < 0x800U) {
    Serial.write(
        static_cast<uint8_t>(
            0xC0U | (code_point >> 6)));
    Serial.write(
        static_cast<uint8_t>(
            0x80U | (code_point & 0x3FU)));
    return;
  }

  Serial.write(
      static_cast<uint8_t>(
          0xE0U | (code_point >> 12)));
  Serial.write(
      static_cast<uint8_t>(
          0x80U |
          ((code_point >> 6) & 0x3FU)));
  Serial.write(
      static_cast<uint8_t>(
          0x80U | (code_point & 0x3FU)));
}

uint8_t BuildBrailleMask(
    const uint8_t* buffer,
    int origin_x,
    int origin_y) {
  uint8_t mask = 0;

  if (IsDisplayPixelSet(buffer, origin_x, origin_y)) {
    mask |= 1U << 0;
  }
  if (IsDisplayPixelSet(buffer, origin_x, origin_y + 1)) {
    mask |= 1U << 1;
  }
  if (IsDisplayPixelSet(buffer, origin_x, origin_y + 2)) {
    mask |= 1U << 2;
  }
  if (IsDisplayPixelSet(buffer, origin_x + 1, origin_y)) {
    mask |= 1U << 3;
  }
  if (IsDisplayPixelSet(buffer, origin_x + 1, origin_y + 1)) {
    mask |= 1U << 4;
  }
  if (IsDisplayPixelSet(buffer, origin_x + 1, origin_y + 2)) {
    mask |= 1U << 5;
  }
  if (IsDisplayPixelSet(buffer, origin_x, origin_y + 3)) {
    mask |= 1U << 6;
  }
  if (IsDisplayPixelSet(buffer, origin_x + 1, origin_y + 3)) {
    mask |= 1U << 7;
  }

  return mask;
}

}  // namespace

Display::Display()
    : canvas_(
          U8G2_R2,
          U8X8_PIN_NONE) {}

void Display::SetLanguage(Language language) {
  language_ = language;
}

void Display::Begin() {
#if !USE_DISPLAY_SIMULATION
  Wire.begin(
      app::kOledSdaPin,
      app::kOledSclPin);
  canvas_.setBusClock(
      app::kOledBusFrequencyHz);
  canvas_.setI2CAddress(
      static_cast<uint8_t>(
          app::kOledI2cAddress << 1));
  canvas_.begin();
#endif

  canvas_.setFontMode(1);
  canvas_.setDrawColor(0);
  canvas_.setFont(
      u8g2_font_5x7_mf);

  Serial.println();
  Serial.println(
      "========================================");
  Serial.println(
      "          REVERSE GEOCACHE");
  Serial.println(
      "========================================");
}

void Display::ShowStartup(
    int32_t attempt_number,
    int32_t attempts_remaining) {
  const bool german =
      language_ == Language::kGerman;

  Serial.println();
  Serial.println("--- ADVENTURE START ---");
  Serial.printf(
      "Attempt: %ld\n",
      static_cast<long>(attempt_number));

  if (attempt_number <= 1) {
    AnimateDialogue(
        german
            ? "Psst... In dieser Box steckt ein Geheimnis."
            : "Psst... There is a secret hiding in this box.",
        "INTRO SECRET",
        true);

    AnimateDialogue(
        german
            ? "Bring mich an den richtigen Ort. Dann öffne ich die Box für dich."
            : "Bring me to the right place, and I will open the box for you.",
        "INTRO GOAL",
        true);

    if (attempts_remaining >= 0) {
      char attempts_text[120];
      snprintf(
          attempts_text,
          sizeof(attempts_text),
          german
              ? "Du darfst %ld Orte ausprobieren. Also, gut überlegen, dann los!"
              : "You may try %ld places. So choose carefully, then off we go!",
          static_cast<long>(
              attempts_remaining));

      AnimateDialogue(
          attempts_text,
          "INTRO ATTEMPTS",
          true);
    } else {
      AnimateDialogue(
          german
              ? "Weck mich an einem Ort. Ich sage dir, wie nah wir dem Zielort sind."
              : "Wake me at a place and I'll tell you how close we are to the target.",
          "INTRO ATTEMPTS",
          true);
    }

    AnimateDialogue(
        german
            ? "Erst mal raus an die frische Luft. Bring mich nach draussen."
            : "First I need a little fresh air. Take me outside.",
        "INTRO OUTSIDE",
        true);

    AnimateDialogue(
        german
            ? "Freie Sicht zum Himmel wäre toll. Dann finde ich heraus, wo wir sind."
            : "A clear view of the sky is best. Then I can figure out where we are.",
        "INTRO SKY",
        true);

    return;
  }

  char welcome_text[120];

  if (attempts_remaining >= 0) {
    snprintf(
        welcome_text,
        sizeof(welcome_text),
        german
            ? "Da bist du ja wieder. Versuch %ld - noch %ld übrig."
            : "There you are again. Attempt %ld - %ld left.",
        static_cast<long>(attempt_number),
        static_cast<long>(
            attempts_remaining));
  } else {
    snprintf(
        welcome_text,
        sizeof(welcome_text),
        german
            ? "Da bist du ja wieder. Versuch %ld. Schauen wir, ob wir näher sind."
            : "There you are again. Attempt %ld. Let's see if we're closer.",
        static_cast<long>(attempt_number));
  }

  AnimateDialogue(
      welcome_text,
      "WELCOME BACK",
      true);

  AnimateDialogue(
      german
          ? "Bring mich nach draussen. Dann schaue ich, wo wir sind."
          : "Take me outside. I'll have a look at where we ended up.",
      "OUTSIDE",
      true);
}

void Display::ShowHoldProgress(uint32_t held_ms) {
  const uint32_t capped_ms =
      std::min<uint32_t>(
          held_ms,
          app::kConfigHoldMs);

  const uint32_t remaining_s =
      app::kConfigHoldMs > capped_ms
          ? (app::kConfigHoldMs -
             capped_ms + 999U) /
                1000U
          : 0U;

  char status_text[96];

  if (language_ == Language::kGerman) {
    snprintf(
        status_text,
        sizeof(status_text),
        "Zu den Einstellungen? Halte noch %lu Sekunden gedrückt.",
        static_cast<unsigned long>(
            remaining_s));
  } else {
    snprintf(
        status_text,
        sizeof(status_text),
        "To the settings? Keep holding for %lu more seconds.",
        static_cast<unsigned long>(
            remaining_s));
  }

  DrawDialogueFrame(
      status_text,
      Utf8CharacterCount(status_text),
      CatAnimation::kIdle1,
      0);
  Present("CONFIG HOLD");
}

void Display::BeginGpsSearch(uint32_t timeout_s) {
  gps_last_draw_ms_ = 0;
  gps_last_status_second_ = UINT32_MAX;
  gps_typing_started_ms_ = millis();
  gps_message_phase_ = 255;
  gps_visible_characters_ = 0;
  gps_message_fully_written_ = false;
  gps_status_text_[0] = '\0';

  UpdateGpsSearch(
      0,
      timeout_s,
      0);
}

void Display::UpdateGpsSearch(
    uint32_t elapsed_s,
    uint32_t timeout_s,
    uint32_t satellites) {
  const uint32_t now_ms = millis();

  uint8_t message_phase = 0;

  if (timeout_s > 0U) {
    const uint32_t first_third =
        timeout_s / 3U;

    const uint32_t second_third =
        (timeout_s * 2U) / 3U;

    if (elapsed_s >= second_third) {
      message_phase = 3;
    } else if (elapsed_s >= first_third) {
      message_phase = 2;
    } else if (elapsed_s >= 10U) {
      message_phase = 1;
    }
  }

  const bool phase_changed =
      message_phase != gps_message_phase_;

  const bool status_second_changed =
      elapsed_s != gps_last_status_second_;

  if (phase_changed) {
    gps_message_phase_ =
        message_phase;

    gps_typing_started_ms_ =
        now_ms;

    gps_visible_characters_ = 0;
    gps_message_fully_written_ = false;

    BuildGpsStatusText(
        elapsed_s,
        timeout_s);

    gps_last_status_second_ =
        elapsed_s;
  } else if (status_second_changed) {
    // Once the current sentence is completely visible, keep the
    // remaining-time number fresh without retyping the whole sentence.
    BuildGpsStatusText(
        elapsed_s,
        timeout_s);

    gps_last_status_second_ =
        elapsed_s;
  }

  const size_t character_count =
      Utf8CharacterCount(
          gps_status_text_);

  if (!gps_message_fully_written_) {
    const size_t desired_visible =
        std::min<size_t>(
            character_count,
            static_cast<size_t>(
                (now_ms - gps_typing_started_ms_) /
                kGpsCharacterDelayMs));

    if (desired_visible !=
        gps_visible_characters_) {
      gps_visible_characters_ =
          desired_visible;
    }

    if (gps_visible_characters_ >=
        character_count) {
      gps_visible_characters_ =
          character_count;

      gps_message_fully_written_ =
          true;
    }
  } else {
    gps_visible_characters_ =
        character_count;
  }

  const bool frame_due =
      gps_last_draw_ms_ == 0U ||
      now_ms - gps_last_draw_ms_ >=
          kGpsFrameDurationMs;

  const bool typing_due =
      !gps_message_fully_written_;

  if (!phase_changed &&
      !status_second_changed &&
      !frame_due &&
      !typing_due) {
    return;
  }

  Serial.printf(
      "[GPS] Searching: %lu/%lu s, satellites: %lu\n",
      static_cast<unsigned long>(elapsed_s),
      static_cast<unsigned long>(timeout_s),
      static_cast<unsigned long>(satellites));

  DrawGpsSearchFrame(
      elapsed_s,
      timeout_s);

  Present(
      "GPS SEARCH",
      phase_changed ||
      status_second_changed ||
      gps_message_fully_written_);

  gps_last_draw_ms_ = now_ms;
}

void Display::ShowDistance(
    double distance_m,
    int32_t tries_remaining) {
  const bool german =
      language_ == Language::kGerman;

  char result_text[128];

  if (distance_m >= 1000.0) {
    if (tries_remaining >= 0) {
      snprintf(
          result_text,
          sizeof(result_text),
          german
              ? "Hmm... noch %.2f km bis zum Zielort. Du hast noch %ld Versuche."
              : "Hmm... still %.2f km from the target. You have %ld attempts left.",
          distance_m / 1000.0,
          static_cast<long>(
              tries_remaining));
    } else {
      snprintf(
          result_text,
          sizeof(result_text),
          german
              ? "Hmm... noch %.2f km bis zum Zielort. Weiter geht's."
              : "Hmm... still %.2f km from the target. On we go.",
          distance_m / 1000.0);
    }
  } else if (tries_remaining >= 0) {
    snprintf(
        result_text,
        sizeof(result_text),
        german
            ? "Oho... nur noch %.0f m bis zum Zielort. Noch %ld Versuche."
            : "Ooh... only %.0f m from the target. %ld attempts left.",
        distance_m,
        static_cast<long>(
            tries_remaining));
  } else {
    snprintf(
        result_text,
        sizeof(result_text),
        german
            ? "Oho... nur noch %.0f m bis zum Zielort. Wir kommen näher."
            : "Ooh... only %.0f m from the target. We're getting closer.",
        distance_m);
  }

  AnimateDialogue(
      result_text,
      "DISTANCE",
      false);
}

void Display::ShowUnlocked(double distance_m) {
  char result_text[112];

  snprintf(
      result_text,
      sizeof(result_text),
      language_ == Language::kGerman
          ? "Wir sind da! Nur %.1f m entfernt. Zeit, das Geheimnis zu lüften."
          : "Here we are! Only %.1f m away. Time to reveal the secret.",
      distance_m);

  AnimateDialogue(
      result_text,
      "UNLOCKED",
      false,
      58,
      900);
}

void Display::ShowFailed() {
  AnimateDialogue(
      language_ == Language::kGerman
          ? "Oh... das waren alle Versuche. Das Geheimnis bleibt heute wohl noch zu."
          : "Oh... those were all the attempts. The secret stays closed for now.",
      "NO ATTEMPTS",
      false);
}

void Display::ShowNoFix() {
  AnimateDialogue(
      language_ == Language::kGerman
          ? "Mhm... ich finde unseren Ort einfach nicht. Hier ist mir die Sicht zu schlecht."
          : "Hmm... I just can't figure out where we are. I can't see well enough from here.",
      "NO FIX",
      false);
}

void Display::ShowGpsFailureShutdown() {
  AnimateDialogue(
      language_ == Language::kGerman
          ? "Ich mache jetzt ein Nickerchen. Bring mich nach draussen und weck mich dort noch einmal."
          : "I'm going to take a nap. Bring me outside and wake me there once more.",
      "GPS SHUTDOWN",
      false,
      68,
      1100);
}

void Display::ShowConfiguration(
    const IPAddress& ip) {
  char status_text[120];

  snprintf(
      status_text,
      sizeof(status_text),
      language_ == Language::kGerman
          ? "Erreichbar über %s - %s. Klicken zum Abschalten."
          : "Available at %s - %s. Click to shut down.",
      app::kAccessPointName,
      ip.toString().c_str());

  AnimateDialogue(
      status_text,
      "CONFIGURATION",
      false,
      48,
      250);
}

void Display::ShowHistory(
    const std::vector<Attempt>& attempts) {
  PrintSerialHistory(attempts);
}

void Display::ShowShutdown() {
  AnimateDialogue(
      language_ == Language::kGerman
          ? "Für heute reicht's. Ich rolle mich zusammen und schlafe ein bisschen. Bis bald."
          : "That's enough for now. I'll curl up and sleep for a while. See you soon.",
      "SHUTDOWN",
      false,
      62,
      900);
}

void Display::AnimateDialogue(
    const char* text,
    const char* screen_name,
    bool wait_for_advance,
    uint32_t character_delay_ms,
    uint32_t hold_after_ms) {
  delay(kDialogueLeadInMs);

  const size_t character_count =
      Utf8CharacterCount(text);

  const uint32_t started_ms =
      millis();

  for (size_t visible = 0;
       visible <= character_count;
       ++visible) {
    const uint32_t elapsed_ms =
        millis() - started_ms;

    const size_t animation_frame =
        elapsed_ms /
            kTalkingFrameDurationMs %
        cat_sprites::kFramesPerAnimation;

    DrawDialogueFrame(
        text,
        visible,
        CatAnimation::kTalking,
        animation_frame);

    const bool final_frame =
        visible == character_count;

    Present(
        screen_name,
        final_frame);

    if (!final_frame) {
      delay(character_delay_ms);
    }
  }

  if (wait_for_advance) {
    WaitForAdvance(
        text,
        screen_name);
    return;
  }

  DrawDialogueFrame(
      text,
      character_count,
      CatAnimation::kIdle1,
      0);
  Present(
      screen_name,
      false);

  delay(hold_after_ms);
}

void Display::WaitForAdvance(
    const char* text,
    const char* screen_name) {
  WaitForButtonRelease();

  CatAnimation idle_animation =
      CatAnimation::kIdle1;

  uint32_t complete_cycles_remaining =
      2U + esp_random() % 9U;

  uint32_t last_frame_ms =
      millis();

  uint32_t last_bounce_ms =
      millis();

  const uint32_t wait_started_ms =
      millis();

  size_t animation_frame = 0;
  int continue_offset_y = 0;

  const size_t character_count =
      Utf8CharacterCount(text);

  bool redraw = true;

  while (true) {
    const uint32_t now_ms =
        millis();

    // Poll the button before doing any OLED transfer.
    if (digitalRead(
            app::kConfigButtonPin) == HIGH) {
      delay(kButtonDebounceMs);

      if (digitalRead(
              app::kConfigButtonPin) == HIGH) {
        WaitForButtonRelease();
        return;
      }
    }

    if (now_ms - wait_started_ms >=
        kDialogueAutoAdvanceMs) {
      return;
    }

    if (now_ms - last_frame_ms >=
        kIdleFrameDurationMs) {
      last_frame_ms = now_ms;

      const size_t previous_frame =
          animation_frame;

      animation_frame =
          (animation_frame + 1U) %
          cat_sprites::kFramesPerAnimation;

      if (previous_frame == 1U &&
          animation_frame == 0U) {
        if (complete_cycles_remaining > 0U) {
          --complete_cycles_remaining;
        }

        if (complete_cycles_remaining == 0U) {
          idle_animation =
              idle_animation ==
                      CatAnimation::kIdle1
                  ? CatAnimation::kIdle2
                  : CatAnimation::kIdle1;

          complete_cycles_remaining =
              2U + esp_random() % 9U;
        }
      }

      redraw = true;
    }

    if (now_ms - last_bounce_ms >=
        kContinueBounceMs) {
      last_bounce_ms = now_ms;

      continue_offset_y =
          continue_offset_y == 0
              ? -1
              : 0;

      redraw = true;
    }

    if (redraw) {
      DrawDialogueFrame(
          text,
          character_count,
          idle_animation,
          animation_frame,
          true,
          continue_offset_y);

      Present(
          screen_name,
          false);

      redraw = false;
    }

    delay(4);
  }
}

void Display::DrawDialogueFrame(
    const char* text,
    size_t visible_characters,
    CatAnimation animation,
    size_t animation_frame,
    bool show_continue,
    int continue_offset_y) {
  canvas_.clearBuffer();

  // White screen background.
  canvas_.setDrawColor(1);
  canvas_.drawBox(
      0,
      0,
      kDisplayWidth,
      kDisplayHeight);

  // Black cat on white background.
  canvas_.setDrawColor(0);
  DrawCat(
      animation,
      animation_frame);

  // Black speech bubble.
  DrawSpeechBubble();

  // White text and continue indicator inside the black bubble.
  canvas_.setDrawColor(1);

  DrawWrappedDialogue(
      text,
      visible_characters);

  if (show_continue) {
    DrawContinueTriangle(
        continue_offset_y);
  }

  // Restore black drawing for callers.
  canvas_.setDrawColor(0);
}


void Display::DrawCat(
    CatAnimation animation,
    size_t frame_index) {
  canvas_.drawXBMP(
      kCatX,
      kCatY,
      cat_sprites::kWidth,
      cat_sprites::kHeight,
      cat_sprites::GetFrame(
          animation,
          frame_index));
}

void Display::DrawSpeechBubble() {
  // Draw color is black here.
  canvas_.drawRBox(
      kBubbleX,
      kBubbleY,
      kBubbleWidth,
      kBubbleHeight,
      4);

  // Filled tail, matching the black bubble.
  canvas_.drawTriangle(
      kBubbleX,
      34,
      kBubbleX,
      44,
      kBubbleX - 6,
      39);
}

void Display::DrawContinueTriangle(int offset_y) {
  const int x = 118;
  const int y = 56 + offset_y;

  canvas_.drawTriangle(
      x - 2,
      y,
      x + 2,
      y,
      x,
      y + 3);
}

void Display::DrawWrappedDialogue(
    const char* text,
    size_t visible_characters) {
  canvas_.setFont(
      u8g2_font_5x7_mf);

  int x = kTextX;
  int baseline_y = kTextY;

  size_t byte_index = 0;
  size_t visible_index = 0;

  while (text[byte_index] != '\0' &&
         visible_index < visible_characters &&
         baseline_y < kDisplayHeight) {
    if (text[byte_index] == '\n') {
      x = kTextX;
      baseline_y += kTextLineHeight;
      ++byte_index;
      ++visible_index;
      continue;
    }

    if (text[byte_index] == ' ') {
      if (x > kTextX) {
        x += kSpaceAdvance;
      }

      ++byte_index;
      ++visible_index;
      continue;
    }

    const size_t word_characters =
        CountWordCharacters(
            text,
            byte_index);

    const int word_width =
        static_cast<int>(
            word_characters) *
        kCharacterAdvance;

    if (x > kTextX &&
        x + word_width > kTextRight) {
      x = kTextX;
      baseline_y += kTextLineHeight;
    }

    while (text[byte_index] != '\0' &&
           text[byte_index] != ' ' &&
           text[byte_index] != '\n' &&
           visible_index < visible_characters) {
      uint16_t code_point = 0;

      const size_t consumed =
          DecodeUtf8(
              text,
              byte_index,
              &code_point);

      DrawGlyph(
          code_point,
          x,
          baseline_y);

      x += kCharacterAdvance;
      byte_index += consumed;
      ++visible_index;
    }
  }
}

void Display::DrawGlyph(
    uint16_t code_point,
    int x,
    int baseline_y) {
  if (code_point == '.') {
    canvas_.drawPixel(
        x + 2,
        baseline_y);
    return;
  }

  if (code_point == ',') {
    canvas_.drawPixel(
        x + 2,
        baseline_y);
    canvas_.drawPixel(
        x + 1,
        baseline_y + 1);
    return;
  }

  char base_character = '\0';
  bool umlaut = false;

  switch (code_point) {
    case 0x00E4:  // ä
      base_character = 'a';
      umlaut = true;
      break;

    case 0x00F6:  // ö
      base_character = 'o';
      umlaut = true;
      break;

    case 0x00FC:  // ü
      base_character = 'u';
      umlaut = true;
      break;

    case 0x00C4:  // Ä
      base_character = 'A';
      umlaut = true;
      break;

    case 0x00D6:  // Ö
      base_character = 'O';
      umlaut = true;
      break;

    case 0x00DC:  // Ü
      base_character = 'U';
      umlaut = true;
      break;

    default:
      if (code_point >= 32U &&
          code_point <= 126U) {
        base_character =
            static_cast<char>(
                code_point);
      } else {
        base_character = '?';
      }
      break;
  }

  char glyph[2] = {
      base_character,
      '\0',
  };

  canvas_.drawStr(
      x,
      baseline_y,
      glyph);

  if (umlaut) {
    canvas_.drawPixel(
        x + 1,
        baseline_y - 7);

    canvas_.drawPixel(
        x + 3,
        baseline_y - 7);
  }
}

void Display::DrawGpsSearchFrame(
    uint32_t elapsed_s,
    uint32_t timeout_s) {
  CatAnimation animation =
      CatAnimation::kIdle1;

  if (!gps_message_fully_written_) {
    // Every GPS status sentence uses the talking animation while
    // its text is being written.
    animation =
        CatAnimation::kTalking;
  } else if (timeout_s > 0U) {
    const uint32_t first_third =
        timeout_s / 3U;

    const uint32_t second_third =
        (timeout_s * 2U) / 3U;

    if (elapsed_s >= second_third) {
      animation =
          CatAnimation::kSleepy;
    } else if (elapsed_s >= first_third) {
      animation =
          CatAnimation::kGettingSleepy;
    } else {
      const uint32_t idle_period =
          elapsed_s / 7U;

      animation =
          idle_period % 2U == 0U
              ? CatAnimation::kIdle1
              : CatAnimation::kIdle2;
    }
  }

  const uint32_t frame_duration_ms =
      animation == CatAnimation::kTalking
          ? kTalkingFrameDurationMs
          : kGpsFrameDurationMs;

  const size_t animation_frame =
      millis() /
          frame_duration_ms %
      cat_sprites::kFramesPerAnimation;

  DrawDialogueFrame(
      gps_status_text_,
      gps_visible_characters_,
      animation,
      animation_frame,
      false,
      0);
}

const char* Display::BuildGpsStatusText(
    uint32_t elapsed_s,
    uint32_t timeout_s) {
  const bool german =
      language_ == Language::kGerman;

  const uint32_t remaining_s =
      timeout_s > elapsed_s
          ? timeout_s - elapsed_s
          : 0U;

  const uint32_t first_third =
      timeout_s / 3U;

  const uint32_t second_third =
      (timeout_s * 2U) / 3U;

  if (elapsed_s < 10U) {
    snprintf(
        gps_status_text_,
        sizeof(gps_status_text_),
        german
            ? "Okay... ich schaue mich um. Das kann einen Moment dauern."
            : "Okay... I'm having a look around. This may take a moment.");
  } else if (elapsed_s < first_third) {
    snprintf(
        gps_status_text_,
        sizeof(gps_status_text_),
        german
            ? "Noch nichts. Ich suche noch %lu Sekunden weiter."
            : "Nothing yet. I'm searching for another %lu seconds.",
        static_cast<unsigned long>(
            remaining_s));
  } else if (elapsed_s < second_third) {
    snprintf(
        gps_status_text_,
        sizeof(gps_status_text_),
        german
            ? "Ich suche noch... aber langsam werde ich müde. Noch etwa %lu Sekunden."
            : "Still looking... but I'm getting sleepy. About %lu seconds left.",
        static_cast<unsigned long>(
            remaining_s));
  } else {
    snprintf(
        gps_status_text_,
        sizeof(gps_status_text_),
        german
            ? "Mrrr... noch etwa %lu Sekunden. Ich döse beim Suchen ein bisschen."
            : "Mrrr... about %lu seconds left. I'll doze a little while I keep looking.",
        static_cast<unsigned long>(
            remaining_s));
  }

  return gps_status_text_;
}

bool Display::WaitForButtonRelease(
    uint32_t timeout_ms) {
  const uint32_t started_ms =
      millis();

  while (digitalRead(
             app::kConfigButtonPin) == HIGH) {
    if (timeout_ms > 0U &&
        millis() - started_ms >=
            timeout_ms) {
      return false;
    }

    delay(5);
  }

  return true;
}


void Display::Present(
    const char* screen_name,
    bool print_simulation_preview) {
#if USE_DISPLAY_SIMULATION
  if (!print_simulation_preview) {
    return;
  }

  Serial.println();
  Serial.printf(
      "[OLED simulation: %s]\n",
      screen_name);
  PrintRasterPreview();
#else
  canvas_.sendBuffer();
#endif
}

void Display::PrintRasterPreview() {
  constexpr uint16_t kBrailleBase =
      0x2800;

  const uint8_t* buffer =
      canvas_.getBufferPtr();

  Serial.println(
      "+----------------------------------------------------------------+");

  for (int y = 0;
       y < kDisplayHeight;
       y += 4) {
    Serial.print('|');

    for (int x = 0;
         x < kDisplayWidth;
         x += 2) {
      const uint8_t braille_mask =
          BuildBrailleMask(
              buffer,
              x,
              y);

      if (braille_mask == 0U) {
        Serial.print(' ');
      } else {
        PrintUtf8CodePoint(
            static_cast<uint16_t>(
                kBrailleBase +
                braille_mask));
      }
    }

    Serial.println('|');
  }

  Serial.println(
      "+----------------------------------------------------------------+");
}

void Display::PrintSerialHistory(
    const std::vector<Attempt>& attempts) {
  if (attempts.empty()) {
    return;
  }

  Serial.println();
  Serial.println(
      "--- RECENT JOURNEY LOG ---");

  int index = 1;

  for (
      std::vector<Attempt>::const_reverse_iterator
          it = attempts.rbegin();
      it != attempts.rend();
      ++it) {
    Serial.printf(
        "%d. %.0f m%s\n",
        index++,
        it->distance_m,
        it->unlocked
            ? " - opened"
            : "");
  }
}
