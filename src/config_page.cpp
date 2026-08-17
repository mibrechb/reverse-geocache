#include "config_page.h"

#include <cmath>

namespace {

String HtmlEscape(const String& value) {
  String output;
  output.reserve(value.length());

  for (size_t index = 0; index < value.length(); ++index) {
    const char character = value[index];

    switch (character) {
      case '&':
        output += "&amp;";
        break;
      case '<':
        output += "&lt;";
        break;
      case '>':
        output += "&gt;";
        break;
      case '"':
        output += "&quot;";
        break;
      default:
        output += character;
        break;
    }
  }

  return output;
}

String FormatDistance(double distance_m) {
  if (distance_m >= 1000.0) {
    return String(distance_m / 1000.0, 2) + " km";
  }

  return String(distance_m, 0) + " m";
}

}  // namespace

String BuildConfigurationPage(
    const Settings& settings,
    int32_t used_tries,
    const std::vector<Attempt>& attempts,
    const String& message) {
  String html;
  html.reserve(10000);

  html +=
      "<!doctype html><html><head>"
      "<meta name='viewport' "
      "content='width=device-width,initial-scale=1'>"
      "<title>Reverse Geocache Setup</title>"
      "<style>"
      "body{font-family:system-ui;margin:0;background:#101820;"
      "color:#f5f7fa}"
      ".wrap{max-width:760px;margin:auto;padding:24px}"
      ".card{background:#1d2a35;padding:20px;border-radius:16px;"
      "margin-bottom:16px}"
      ".grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}"
      "label{display:block;margin-top:14px}"
      "input{box-sizing:border-box;width:100%;padding:11px;"
      "margin-top:5px;border-radius:8px;border:1px solid #607080;"
      "background:#0e151b;color:white}"
      "button{margin-top:18px;padding:12px 18px;border:0;"
      "border-radius:10px;font-weight:700;cursor:pointer}"
      ".secondary{background:#d7dde3;color:#101820}"
      ".danger{background:#ffb3b3;color:#101820}"
      ".msg{padding:12px;background:#244f38;border-radius:8px}"
      ".counter{font-size:2rem;font-weight:700;margin:.25rem 0}"
      ".hint,small{color:#b9c5ce}"
      ".table-wrap{overflow-x:auto}"
      "table{width:100%;border-collapse:collapse;margin-top:12px}"
      "th,td{text-align:left;padding:10px;border-bottom:1px solid #40505d}"
      "th{color:#b9c5ce;font-size:.85rem;text-transform:uppercase}"
      ".status-open{color:#9de3ae;font-weight:700}"
      ".status-closed{color:#f2c27b}"
      ".actions{display:flex;flex-wrap:wrap;gap:10px}"
      ".actions form{margin:0}"
      "@media(max-width:560px){.grid{grid-template-columns:1fr}}"
      "</style></head><body><div class='wrap'>";

  html +=
      "<h1>Reverse Geocache</h1>"
      "<p>Choose where the journey ends and how the box behaves.</p>";

  if (!message.isEmpty()) {
    html +=
        "<p class='msg'>" +
        HtmlEscape(message) +
        "</p>";
  }

  html +=
      "<form class='card' id='config-form' method='post' action='/save'>"
      "<h2>Destination</h2>"
      "<div class='grid'>";

  html +=
      "<label>Latitude"
      "<input id='lat' name='lat' type='text' inputmode='decimal' "
      "autocomplete='off' spellcheck='false' "
      "pattern='-?[0-9]+([.][0-9]+)?' value='" +
      String(settings.target_latitude, 6) +
      "'></label>";

  html +=
      "<label>Longitude"
      "<input id='lon' name='lon' type='text' inputmode='decimal' "
      "autocomplete='off' spellcheck='false' "
      "pattern='-?[0-9]+([.][0-9]+)?' value='" +
      String(settings.target_longitude, 6) +
      "'></label>"
      "</div>"
      "<p class='hint'>Use a dot as decimal separator. "
      "Pasted commas are converted automatically.</p>";

  html +=
      "<label>Unlock radius in metres"
      "<input name='radius' type='number' min='1' step='1' value='" +
      String(settings.unlock_radius_m, 0) +
      "'></label>";

  html += "<h2>Journey rules</h2>";

  html +=
      "<label>Display language"
      "<select name='language' style='box-sizing:border-box;width:100%;"
      "padding:11px;margin-top:5px;border-radius:8px;"
      "border:1px solid #607080;background:#0e151b;color:white'>"
      "<option value='de'";

  if (settings.language == Language::kGerman) {
    html += " selected";
  }

  html += ">Deutsch</option><option value='en'";

  if (settings.language == Language::kEnglish) {
    html += " selected";
  }

  html += ">English</option></select></label>";

  html +=
      "<label>Maximum tries "
      "<small>0 means unlimited</small>"
      "<input name='tries' type='number' min='0' value='" +
      String(settings.max_tries) +
      "'></label>";

  html +=
      "<label>GPS timeout in seconds"
      "<input name='gps_timeout_s' type='number' min='10' value='" +
      String(settings.gps_timeout_ms / 1000UL) +
      "'></label>";

  html +=
      "<label>Show result for seconds"
      "<input name='display_s' type='number' min='1' value='" +
      String(settings.result_display_ms / 1000UL) +
      "'></label>";


html +=
    "<h2>Servo actuator</h2>"
    "<p class='hint'>Remove the servo horn from the lock while "
    "calibrating. Save changes before using the test buttons. "
    "The GH-S37D timing is fixed in firmware; only the locked "
    "and unlocked positions need calibration.</p>"
    "<div class='grid'>";

html +=
    "<label>Locked angle"
    "<input name='servo_locked_angle' type='number' "
    "min='0' max='180' value='" +
    String(settings.servo.locked_angle) +
    "'></label>";

html +=
    "<label>Unlocked angle"
    "<input name='servo_unlocked_angle' type='number' "
    "min='0' max='180' value='" +
    String(settings.servo.unlocked_angle) +
    "'></label>";

html +=
    "</div>"
    "<p class='hint'>Fixed servo control: 50 Hz, "
    "1000-2000 microsecond pulse range and an 800 ms movement "
    "window. The output finishes after a complete frame and "
    "then remains low.</p>";

  html +=
      "<label><input style='width:auto' "
      "name='show_history' type='checkbox' value='1'";

  if (settings.show_history) {
    html += " checked";
  }

  html +=
      "> Show recent distances after each attempt</label>"
      "<button type='submit'>Save configuration</button>"
      "</form>";


  html +=
      "<div class='card'>"
      "<h2>Servo test</h2>"
      "<p class='hint'>These buttons use the last saved servo settings. "
      "Keep the mechanism clear while testing.</p>"
      "<div class='actions'>"
      "<form method='post' action='/test-servo-lock'>"
      "<button class='secondary' type='submit'>Move to locked position</button>"
      "</form>"
      "<form method='post' action='/test-servo-unlock'>"
      "<button class='secondary' type='submit'>Move to unlocked position</button>"
      "</form>"
      "</div>"
      "</div>";

  html +=
      "<div class='card'>"
      "<h2>Try counter</h2>"
      "<p class='hint'>Attempts already used</p>"
      "<p class='counter'>" +
      String(used_tries) +
      "</p>"
      "<form method='post' action='/set-tries'>"
      "<label>Set current counter"
      "<input name='used_tries' type='number' min='0' value='" +
      String(used_tries) +
      "'></label>"
      "<button class='secondary' type='submit'>Update counter</button>"
      "</form>"
      "<form method='post' action='/reset-tries'>"
      "<button class='secondary' type='submit'>Reset counter to 0</button>"
      "</form>"
      "</div>";

  html +=
      "<div class='card'>"
      "<h2>Distance history</h2>";

  if (attempts.empty()) {
    html +=
        "<p class='hint'>No journey attempts have been stored yet.</p>";
  } else {
    html +=
        "<div class='table-wrap'><table>"
        "<thead><tr>"
        "<th>#</th>"
        "<th>Distance</th>"
        "<th>Result</th>"
        "<th>Recorded at</th>"
        "</tr></thead><tbody>";

    int display_index = static_cast<int>(attempts.size());

    for (std::vector<Attempt>::const_reverse_iterator it =
             attempts.rbegin();
         it != attempts.rend();
         ++it) {
      html += "<tr><td>" + String(display_index--) + "</td>";
      html += "<td>" + FormatDistance(it->distance_m) + "</td>";

      if (it->unlocked) {
        html += "<td class='status-open'>Opened</td>";
      } else {
        html += "<td class='status-closed'>Closed</td>";
      }

      html +=
          "<td>" +
          String(it->timestamp_s) +
          " s after boot</td></tr>";
    }

    html += "</tbody></table></div>";

    html +=
        "<form method='post' action='/clear-history' "
        "onsubmit=\"return confirm('Clear all stored history?');\">"
        "<button class='danger' type='submit'>Clear distance history</button>"
        "</form>";
  }

  html += "</div>";

  html +=
      "<script>"
      "(function(){"
      "const form=document.getElementById('config-form');"
      "const lat=document.getElementById('lat');"
      "const lon=document.getElementById('lon');"
      "function normalize(value){"
      "return String(value).trim().replace(/,/g,'.');"
      "}"
      "function apply(input){input.value=normalize(input.value);}"
      "lat.addEventListener('input',function(){apply(lat);});"
      "lon.addEventListener('input',function(){apply(lon);});"
      "lat.addEventListener('paste',function(){"
      "setTimeout(function(){apply(lat);},0);"
      "});"
      "lon.addEventListener('paste',function(){"
      "setTimeout(function(){apply(lon);},0);"
      "});"
      "form.addEventListener('submit',function(){"
      "apply(lat);apply(lon);"
      "});"
      "})();"
      "</script>"
      "</div></body></html>";

  return html;
}
