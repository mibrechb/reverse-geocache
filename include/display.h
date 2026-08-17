#ifndef DISPLAY_H_
#define DISPLAY_H_

#include <Arduino.h>
#include <U8g2lib.h>

#include <vector>

#include "app_types.h"
#include "cat_sprites.h"

class Display {
 public:
  Display();

  void Begin();
  void SetLanguage(Language language);

  void ShowStartup(
      int32_t attempt_number,
      int32_t attempts_remaining);

  void ShowHoldProgress(uint32_t held_ms);

  void BeginGpsSearch(uint32_t timeout_s);
  void UpdateGpsSearch(
      uint32_t elapsed_s,
      uint32_t timeout_s,
      uint32_t satellites);

  void ShowDistance(
      double distance_m,
      int32_t tries_remaining);
  void ShowUnlocked(double distance_m);
  void ShowFailed();
  void ShowNoFix();
  void ShowGpsFailureShutdown();
  void ShowConfiguration(const IPAddress& ip);
  void ShowHistory(const std::vector<Attempt>& attempts);
  void ShowShutdown();

 private:
  void AnimateDialogue(
      const char* text,
      const char* screen_name,
      bool wait_for_advance = false,
      uint32_t character_delay_ms = 68,
      uint32_t hold_after_ms = 650);

  void WaitForAdvance(
      const char* text,
      const char* screen_name);

  void DrawDialogueFrame(
      const char* text,
      size_t visible_characters,
      CatAnimation animation,
      size_t animation_frame,
      bool show_continue = false,
      int continue_offset_y = 0);


  void DrawCat(
      CatAnimation animation,
      size_t frame_index);
  void DrawSpeechBubble();
  void DrawContinueTriangle(int offset_y);

  void DrawWrappedDialogue(
      const char* text,
      size_t visible_characters);

  void DrawGlyph(
      uint16_t code_point,
      int x,
      int baseline_y);

  void DrawGpsSearchFrame(
      uint32_t elapsed_s,
      uint32_t timeout_s);

  const char* BuildGpsStatusText(
      uint32_t elapsed_s,
      uint32_t timeout_s);

  bool WaitForButtonRelease(uint32_t timeout_ms = 0);

  void Present(
      const char* screen_name,
      bool print_simulation_preview = true);
  void PrintRasterPreview();
  void PrintSerialHistory(
      const std::vector<Attempt>& attempts);

  Language language_ = Language::kGerman;

  uint32_t gps_last_draw_ms_ = 0;
  uint32_t gps_last_status_second_ = UINT32_MAX;
  uint32_t gps_typing_started_ms_ = 0;
  uint8_t gps_message_phase_ = 255;
  size_t gps_visible_characters_ = 0;
  bool gps_message_fully_written_ = false;
  char gps_status_text_[128] = {};

  U8G2_SSD1306_128X64_NONAME_F_HW_I2C canvas_;
};

#endif  // DISPLAY_H_
