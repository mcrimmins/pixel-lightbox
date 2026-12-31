#include "trial.h"
#include "config.h"
#include "net.h"
#include <esp_ota_ops.h>

// Stops the Arduino core from accepting every update as soon as it starts.
extern "C" bool verifyRollbackLater() { return true; }

static bool trial = false;

void trialBegin() {
  esp_ota_img_states_t st;
  const esp_partition_t* run = esp_ota_get_running_partition();
  trial = esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
  Serial.printf("Running from %s%s\n", run->label, trial ? " (new update, on trial)" : "");
}

void trialTick() {
  if (!trial) return;
  uint32_t now = millis();
  bool working = netOnline() || (!netHasSavedWifi() && netSetupOpen());
  if (working && now > TRIAL_GOOD_AFTER) {
    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) { trial = false; Serial.println("Update accepted"); }
  } else if (now > TRIAL_GIVE_UP) {
    Serial.println("Update never got online. Going back to the old version.");
    delay(100);
    esp_ota_mark_app_invalid_rollback_and_reboot();
    trial = false;                                        // only reached if there is nothing to go back to
  }
}
bool trialRunning() { return trial; }
bool trialLastUpdateUndone() { return esp_ota_get_last_invalid_partition() != nullptr; }
