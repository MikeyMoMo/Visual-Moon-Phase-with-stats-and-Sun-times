/*******************************************************************************************/
void Build_and_Show()
/*******************************************************************************************/
{
  static int iHTTP_WaitTime;
  static int iPrev_PA_min = -1;
  static bool lastFetchFailed = false;
  static int failCount = 0;
  static const int maxFails = 3;
  static float fArrowRot;

  if (iSec % 10 == 2) AddStars();

  spriteSF_Base.pushToSprite(&spriteSF, 22, 22);
  spriteMoonInvis.fillSprite(TFT_BLACK);

  if (showMoon) {
    time_t epoch = get_epoch_time();
    moonData = moonPhase.getPhase();
    floatwork = strtof(moon_illum_pct, NULL);
    iMoon_Angle = constrain(int(lround(fabs(floatwork))), 0, 100);
    iMoon_Angle &= ~1;  // Align to 2° increments
    if (floatwork >= 0) {
      iMoon_Angle = phaseConversion[iMoon_Angle];
    }
    else
    {
      iMoon_Angle = phaseConversion[100 - iMoon_Angle] + 180;
    }
    sprintf(moonPhasePic, "/m%03i.jpg", iMoon_Angle);  // Full brightness
    Phase = iMoon_Angle;
    //    Phase = orient.adjustedAngle;  // Used elsewhere, don't delete
    targetSprite = &spriteMoonInvis;
    JPB_RC = TJpgDec.drawFsJpg(0, 0, moonPhasePic, LittleFS);
    if (JPB_RC != JDR_OK)
      Serial.printf("Picture %s load failed with error %i\r\n", moonPhasePic, JPB_RC);

    // Draw circle if invisible
    if (iIN_RANGE(iMoon_Angle, 328, 32))
      spriteMoonInvis.drawCircle(50, 50, 38, 0x7BCF);

    // Push rotated moon sprite
    spriteMoonInvis.pushRotated(&spriteSF, moon_parallactic_angle, TFT_BLACK);
  }
  spriteSF.pushToSprite(&spriteBG, 0, 0);

  spriteBG.setTextColor(TFT_WHITE, SpriteDarkBlueBG);

  // Time
  strftime(chBuffer, sizeof(chBuffer), "%T", &timeinfo);
  spriteBG.drawString("Time:",  149, dispLine1, 4);
  spriteBG.drawString(chBuffer, 215, dispLine1, 4);

  // Date
  strftime(chBuffer, sizeof(chBuffer), "%D", &timeinfo);
  spriteBG.drawString("Date:",  149, dispLine2, 4);
  spriteBG.drawString(chBuffer, 215, dispLine2, 4);

  // Moon Rise

  spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));
  time(&now);
  mr.calculate(latitude, longitude, now);
  if (mr.riseTime <= now) {
    // The set time has already occurred.
    // Save this just past time in a tm structure for later alternating display.
    moonPrevEventEpoch = mr.riseTime; // Save for display later.
    // Remember to alternate display times,
    //  one white (just past) and one yellow (tomorrow).
    //    show2MoonTimes = true;
    // Get the time of the next event (in this case, moon set).
    mr.calculate(latitude, longitude, now + 86400);  // Check tomorrow
    // Remember the epoch for possible use later
    moonEventEpoch = mr.riseTime;
    show2MoonTimes = ((moonEventEpoch - now) > 86400);
    // Load up the tm structure for later retrieval
    moon_tm = localtime(&moonEventEpoch);

    // If the rise time is more than a day away, I change the label and
    //  value to yellow.  I think it is obvious enough that it is tomorrow
    //  so I dropped off the red coloration.
  }
  else
  {
    show2MoonTimes = false;
    moonEventEpoch = mr.riseTime;
    moon_tm = localtime(&moonEventEpoch);
    //    strftime(chBuffer, sizeof(chBuffer), "%T", moon_tm);
  }
  if (moonEventEpoch == 0)
  {
    spriteBG.drawString("--:--:--", 215, dispLine3, 4);
  }
  else if (show2MoonTimes)
  {
    //    Serial.printf("now: %ld prev: %ld diff: %ld mod=%ld\r\n",
    //                  (long)now,
    //                  (long)moonPrevEventEpoch,
    //                  (long)(now - moonPrevEventEpoch),
    //                  (long)((now - moonPrevEventEpoch) % 6));
    if (((now - moonPrevEventEpoch) % 6) < 3)
    {
      moon_tm = localtime(&moonEventEpoch);
      strftime(chBuffer, sizeof(chBuffer), "%T", moon_tm);
      spriteBG.setTextColor(TFT_YELLOW, RGB565(0, 0, 166));
    }
    else
    {
      moon_tm = localtime(&moonPrevEventEpoch);
      strftime(chBuffer, sizeof(chBuffer), "%T", moon_tm);
      spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));
    }
    spriteBG.drawString("Rise:", 149, dispLine3, 4);
    spriteBG.drawString(chBuffer, 215, dispLine3, 4);
  }
  else
  {
    moon_tm = localtime(&moonEventEpoch);
    strftime(chBuffer, sizeof(chBuffer), "%T", moon_tm);
    spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));
    spriteBG.drawString("Rise:", 149, dispLine3, 4);
    spriteBG.drawString(chBuffer, 215, dispLine3, 4);
  }

  // Moon Set

  spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));
  mr.calculate(latitude, longitude, now);  // Reset times to today
  if (mr.setTime <= now) {
    // The set time has already occurred.  About 50 minutes past of less.
    // Save this just past time in a tm structure for later alternating display.
    moonPrevEventEpoch = mr.setTime; // Save for display later.
    mr.calculate(latitude, longitude, now + 86400);  // Check tomorrow
    // Remember the epoch for possible use later
    moonEventEpoch = mr.setTime;
    show2MoonTimes = ((moonEventEpoch - now) > 86400);
    moon_tm = localtime(&moonEventEpoch);
  }
  else
  {
    show2MoonTimes = false;
    moonEventEpoch = mr.setTime;
    moon_tm = localtime(&moonEventEpoch);
  }
  if (moonEventEpoch == 0)
  {
    spriteBG.drawString("--:--:--", 215, dispLine4, 4);
  }
  else if (show2MoonTimes)
  {
    //    Serial.printf("now: %ld prev: %ld diff: %ld mod=%ld\r\n",
    //                  (long)now,
    //                  (long)moonPrevEventEpoch,
    //                  (long)(now - moonPrevEventEpoch),
    //                  (long)((now - moonPrevEventEpoch) % 6));
    if (((now - moonPrevEventEpoch) % 6) < 3)
    {
      moon_tm = localtime(&moonEventEpoch);
      strftime(chBuffer, sizeof(chBuffer), "%T", moon_tm);
      spriteBG.setTextColor(TFT_YELLOW, RGB565(0, 0, 166));
    }
    else
    {
      moon_tm = localtime(&moonPrevEventEpoch);
      strftime(chBuffer, sizeof(chBuffer), "%T", moon_tm);
      spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));
    }
    spriteBG.drawString("Set:", 149, dispLine4, 4);
    spriteBG.drawString(chBuffer, 215, dispLine4, 4);
  }
  else
  {
    moon_tm = localtime(&moonEventEpoch);
    strftime(chBuffer, sizeof(chBuffer), "%T", moon_tm);
    spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));
    spriteBG.drawString("Set:", 149, dispLine4, 4);
    spriteBG.drawString(chBuffer, 215, dispLine4, 4);
  }
  spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));  // Reset to default colors

  // Visible
  snprintf(illumBuffer, sizeof(illumBuffer), "Vis: %s", mr.isVisible ? "Y" : "N");
  spriteBG.drawString(illumBuffer, 149, dispLine5, 4);

  // Phase text
  spriteBG.fillRect(0, dispLine6, tft.width(), tft.height(), SpriteDarkBlueBG);
  spriteBG.setTextColor(TFT_YELLOW, SpriteDarkBlueBG);
  if (millis() > BLChangeMillis + showPhaseDelay) {
    // Format into buffer for drawString
    String phaseText = MoonPhaseLabel(moonData.angleDeg);
    if (iGotAstronomyNumbers > 0) {
      floatwork = strtof(moon_illum_pct, NULL);
      snprintf(illumBuffer, sizeof(illumBuffer), " (%d%%)", int(round(fabs(floatwork))));
      phaseText += illumBuffer;
    }
    spriteBG.drawString(phaseText, 6, dispLine6 + 5, 4);
  } else {
    tft.setTextDatum(TL_DATUM);
    spriteBG.setTextPadding(tft.width());
    spriteBG.drawString(chBLChange, 6, dispLine6 + 5, 4);
    spriteBG.setTextPadding(0);
  }

  targetSprite = &spriteAR;
  //  spriteAR.fillSprite(SpriteDarkBlueBG);  // Dark background blue
  JPB_RC = TJpgDec.drawFsJpg(0, 0, "/20x20 Arrow.jpg", LittleFS);
  if (JPB_RC != JDR_OK)
    Serial.printf("Arrow load failed with error %i\r\n", JPB_RC);
  spriteAR.setPivot(spriteAR.width() / 2, spriteAR.height() / 2);
  // This arrow is not tethered to the standard compass used on the earth's surface.
  // It is a pointer to where the moon around the earth relative to where you are on
  //  the surface of the earth.
  // If it is above the middle, the moon might be visible (sunlight, clouds, etc.).
  // If it is below the middle, the moon is behind the earth from where you are.

  // Don't show the arrow until there are 2 samples for trend and quadrant and angle.
  // Need two altitude samples before rise/fall direction is reliable.  Really, need
  //  a current and previous so the trending direction can be found.
  // Without this delay, the arrow can point into quadrant 0 for up to 10 minutes
  //  during startup because prevAlt is still uninitialized.

  if (iGotAstronomyNumbers > 0) { // If rotation info retrieved and calculated...
    snprintf(illumBuffer, sizeof(illumBuffer), "Dir:%s",
             DegreesToCompass16(moon_azimuth));
    spriteBG.setTextColor(TFT_WHITE, RGB565(0, 0, 166));
    spriteBG.drawString(illumBuffer, 215, dispLine5, 4);
  } else {
    if (iPrevMin != iMin) {
      debugTime();
      Serial.println("Waiting for 1 MS sample to get moon azimuth.");
    }
  }

  if (iGotAstronomyNumbers > 1) { // If rotation info retrieved and calculated...
    spriteARot.fillSprite(SpriteDarkBlueBG);  // Dark background blue
    spriteAR.pushRotated(&spriteARot, fArrowRot, SpriteDarkBlueBG);
    // Was 269 to be under the middle compass letter
    spriteARot.pushToSprite(&spriteBG, 285, dispLine6);
  } else {
    if (iPrevMin != iMin) {
      debugTime();
      Serial.println("Waiting for 2 MS samples to get arrow information & trend");
    }
  }
  spriteBG.pushSprite(0, 0);  // Show the finished form of the display sprite.

  // Modulo lanes:
  //
  // (iMin % 5) == 0 -> 00,05,10,15,20,25,30,35,40,45,50,55
  // (iMin % 5) == 1 -> 01,06,11,16,21,26,31,36,41,46,51,56
  // (iMin % 5) == 2 -> 02,07,12,17,22,27,32,37,42,47,52,57
  // (iMin % 5) == 3 -> 03,08,13,18,23,28,33,38,43,48,53,58
  // (iMin % 5) == 4 -> 04,09,14,19,24,29,34,39,44,49,54,59
  //
  // Using lane 2 so the weather fetch never collides with the
  //  top-of-hour processing.

  iHTTP_WaitTime = 5;  // Hurry up until we have historical data.
  if (iGotAstronomyNumbers > 1) iHTTP_WaitTime = 30;  // Got it all.  Can relax now.

  // Case 1: Normal 20‑minute fetch
  if (!lastFetchFailed && (iMin % iHTTP_WaitTime == 2) && (iPrev_PA_min != iMin)) {
    if (GetMoonData()) {
      // Serial.println(". Fetch succeeded.");
      iGotAstronomyNumbers++;
      lastFetchFailed = false;
      failCount = 0;
      iPrev_PA_min = iMin;
      fDeclination = moonDeclination(latitude, moon_altitude, moon_azimuth);
      fMaxAltitude = maxMoonAltitude(latitude, fDeclination);
      fMinAltitude = minMoonAltitude(latitude, fDeclination);
      fArrowRot = ComputeArrow(moon_altitude);
    } else {
      Serial.println("Fetch of PA failed. Will retry every minute.");
      lastFetchFailed = true;
      failCount = 1;
      iPrev_PA_min = iMin;
    }
  }

  // Case 2: Retry after a failure — on next minute change
  else if (lastFetchFailed && (iPrev_PA_min != iMin)) {
    Serial.printf("Retry attempt %d at %02d:%02d...", failCount, iHour, iMin);
    if (GetMoonData()) {
      Serial.printf("PA Fetch Retry %d succeeded.\r\n", failCount);
      iGotAstronomyNumbers++;
      lastFetchFailed = false;
      failCount = 0;
      iPrev_PA_min = iMin;
      fDeclination = moonDeclination(latitude, moon_altitude, moon_azimuth);
      fMaxAltitude = maxMoonAltitude(latitude, fDeclination);
      fMinAltitude = minMoonAltitude(latitude, fDeclination);
      fArrowRot = ComputeArrow(moon_altitude);
    } else {
      debugTime(); Serial.println("Retry failed.");
      failCount++;
      iPrev_PA_min = iMin;
      if (failCount >= maxFails) {
        Serial.println("\r\nMax retries reached. Waiting until next fetch time.");
        lastFetchFailed = false;
        failCount = 0;
      }
    }
  }
}
/*******************************************************************************************/
bool iInRange (int v, int low, int high)  // Inclusive
/*******************************************************************************************/
{
  return (low <= high) ? (v >= low && v <= high) : (v >= low || v <= high);
}
/***************************************************************************/
bool xInRange (int v, int low, int high)  // Exclusive
/***************************************************************************/
{
  return (low <= high) ? (v > low && v < high) : (v > low || v < high);
}
/*******************************************************************************************/
void ShowFuturePhases()
/*******************************************************************************************/
{
  int useLine = dispLine1;
  int hoursChecked = 0;

  bool NM_Done = false;
  bool FQ_Done = false;
  bool FM_Done = false;
  bool LQ_Done = false;

  tft.setTextDatum(TL_DATUM);
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, tft.width(), dispLine5, RGB565(150, 53, 73));
  time_t epoch = get_epoch_time();

  tft.setTextColor(TFT_WHITE, RGB565(150, 53, 73));
  // Serial.println("Get phase dates.");

  Serial.println("Times could be +/- 15 minutes.");

  while (!(NM_Done && FQ_Done && FM_Done && LQ_Done) &&
         hoursChecked < 3000)
  {
    //    Serial.println(epoch);
    moonData = moonPhase.getPhase(epoch);
    angleExact = moonData.angleExact;

    // Done here to avoid the 2º alignment in AdjustedMoonAngle and it is a float here.
    if (latitude < 0.) {  // Is this in the southern hemisphere?
      angleExact = 360. - angleExact;
      if (angleExact == 360.0) angleExact = 0.0;
    }

    if (iIN_RANGE(angleExact, 0., 5.) && !NM_Done) {
      NM_Done = true;
      tft.drawString("New Moon", 4, useLine, 4);
      tmlocalTime = localtime(&epoch);
      strftime(chBuffer, sizeof(chBuffer), "%a %b %d", tmlocalTime);
      tft.drawString(chBuffer, 170, useLine, 4); useLine += font4Height;
      strftime(chBuffer, sizeof(chBuffer), "New Moon\t%c ", tmlocalTime);
      Serial.print(chBuffer);
      Serial.printf("at %.1fº, Lit %.2fº\r\n", angleExact, moonData.amountLit);
      epoch += 550000;  // 24 Hrs * 6 Days * 3600 Seconds/Hr + 1 hour
    }

    if (iIN_RANGE(angleExact, 90., 95.) && !FQ_Done) {
      FQ_Done = true;
      tmlocalTime = localtime(&epoch);
      strftime(chBuffer, sizeof(chBuffer), "%a %b %d", tmlocalTime);
      tft.drawString("First Quarter", 4, useLine, 4);
      tft.drawString(chBuffer, 170, useLine, 4); useLine += font4Height;
      strftime(chBuffer, sizeof(chBuffer), "First Quarter\t%c ", tmlocalTime);
      Serial.print(chBuffer);
      Serial.printf("at %.1fº, Lit %.2fº\r\n", angleExact, moonData.amountLit);
      epoch += 550000;  // 24 Hrs * 6 Days * 3600 Seconds/Hr + 1 hour
    }

    if (iIN_RANGE(angleExact, 180., 185.) && !FM_Done) {
      FM_Done = true;
      tmlocalTime = localtime(&epoch);
      strftime(chBuffer, sizeof(chBuffer), "%a %b %d", tmlocalTime);
      tft.drawString("Full Moon", 4, useLine, 4);
      tft.drawString(chBuffer, 170, useLine, 4); useLine += font4Height;
      strftime(chBuffer, sizeof(chBuffer), "Full Moon\t%c ", tmlocalTime);
      Serial.print(chBuffer);
      Serial.printf("at %.1fº, Lit %.2fº\r\n", angleExact, moonData.amountLit);
      epoch += 550000;  // 24 Hrs * 6 Days * 3600 Seconds/Hr + 1 hour
    }

    if (iIN_RANGE(angleExact, 270., 275.) && !LQ_Done) {
      LQ_Done = true;
      tmlocalTime = localtime(&epoch);
      strftime(chBuffer, sizeof(chBuffer), "%a %b %d", tmlocalTime);
      tft.drawString("Last Quarter", 4, useLine, 4);
      tft.drawString(chBuffer, 170, useLine, 4); useLine += font4Height;
      strftime(chBuffer, sizeof(chBuffer), "Last Quarter\t%c ", tmlocalTime);
      Serial.print(chBuffer);
      Serial.printf("at %.1fº, Lit %.2fº\r\n", angleExact, moonData.amountLit);
      epoch += 550000;  // 24 Hrs * 6 Days * 3600 Seconds/Hr + 1 hour
    }
    hoursChecked++;
    epoch += 900;  // advance one-quarter hour
  }
  // Footer
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("Press either button to return.", 1, dispLine6, 4);
}
/*******************************************************************************************/
void CheckButtons()
/*******************************************************************************************/
{
  int pressLength = 0;
  int prevBL = tftBL_Lvl;

  if ((digitalRead(topButton) == BUTTON_PRESSED) ||
      (digitalRead(bottomButton) == BUTTON_PRESSED)) {
    delay(250);
    if ((digitalRead(topButton) == BUTTON_PRESSED) &&
        (digitalRead(bottomButton) == BUTTON_PRESSED)) {
      Serial.printf("%lu - Both buttons pressed, do menuing.\r\n", millis());
      while ((digitalRead(topButton) == BUTTON_PRESSED) ||
             (digitalRead(bottomButton) == BUTTON_PRESSED));
      doMenu();
      return;
    }
  }

  tft.setTextDatum(TL_DATUM);
  // Allow the user to adjust backlight brightness.
  while ((digitalRead(topButton) == BUTTON_PRESSED) &&
         (tftBL_Lvl <= MAX_BRIGHTNESS))
  {
    delay(200);
    if (digitalRead(bottomButton) == BUTTON_PRESSED) {
      Serial.printf("%lu - Both buttons pressed, do menuing.\r\n", millis());
      doMenu();
      return;
    }

    // Increase.
    pressLength++;
    if (pressLength > 10) BLchange = 8;
    else if (pressLength > 5) BLchange = 4;
    else BLchange = 2;
    tftBL_Lvl += BLchange;
    if (prevBL == 0) {
      tft.writecommand(ST7789_DISPON);  // Turn on display hardware.
      Serial.println("Turning on display");
      delay(100);
      prevBL = tftBL_Lvl;
    }
    if (tftBL_Lvl > MAX_BRIGHTNESS)
      tftBL_Lvl = MAX_BRIGHTNESS;
    ledcWrite(TFT_BL, tftBL_Lvl);
    BLChangeMillis = millis();
    sprintf(chBLChange, "Brightness: %i", tftBL_Lvl);
    // Serial.println(chBLChange);
    Build_and_Show();
  }

  while ((digitalRead(bottomButton)) == BUTTON_PRESSED &&
         (tftBL_Lvl >= MIN_BRIGHTNESS))
  {
    delay(200);
    if (digitalRead(topButton) == BUTTON_PRESSED) {
      Serial.printf("%lu - Both buttons pressed, do menuing.\r\n", millis());
      doMenu();
      return;
    }

    // Decrease.
    pressLength++;
    if (pressLength > 10) BLchange = 8;
    else if (pressLength > 5) BLchange = 4;
    else BLchange = 2;
    tftBL_Lvl -= BLchange;

    if (tftBL_Lvl < MIN_BRIGHTNESS) tftBL_Lvl = MIN_BRIGHTNESS;

    ledcWrite(TFT_BL, tftBL_Lvl);
    BLChangeMillis = millis();
    if (tftBL_Lvl == MIN_BRIGHTNESS && prevBL > MIN_BRIGHTNESS) {
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_YELLOW, TFT_BLACK);
      tft.setTextDatum(TC_DATUM);
      ledcWrite(TFT_BL, 200);
      tft.drawString("User commanded to", tft.width() / 2, dispLine2, 4);
      tft.drawString("turn off screen.", tft.width() / 2, dispLine4, 4);
      Serial.println("User commanded screen off.");
      delay(3000);
      ledcWrite(TFT_BL, tftBL_Lvl);
      tft.writecommand(ST7789_DISPOFF);  // Turn off display hardware.
      delay(100);
    } else {
      sprintf(chBLChange, "Brightness: %i", tftBL_Lvl);
      // Serial.println(chBLChan
      Build_and_Show();
    }
    prevBL = tftBL_Lvl;
  }
}
/*******************************************************************************************/
void doMenu()
/*******************************************************************************************/
{
  int highlight = 1;
  tft.fillScreen(TFT_BLACK);

  // Wait for unpress of both buttons
  while ((digitalRead(topButton) == BUTTON_PRESSED) ||
         (digitalRead(bottomButton) == BUTTON_PRESSED));

  menuHide = millis() + MENU_HIDE_TIME;

  while (millis() < menuHide) {
    // Menu item 1: Show Moon Phase Dates
    spriteMenu.fillSprite(TFT_BLACK);
    spriteMenu.setTextColor(highlight == 1 ? TFT_BLACK : TFT_YELLOW,
                            highlight == 1 ? TFT_YELLOW : TFT_BLACK);
    spriteMenu.drawString("Show Moon Phase Dates", 0, 10, 4);
    // Serial.println("Show Moon ; Dates");
    spriteMenu.drawFastHLine(0, SPR_MENU_HEIGHT - 1, tft.width(), TFT_YELLOW);
    spriteMenu.pushSprite(0, 10);

    // Menu item 2: Show Sun Rise/Set Times
    spriteMenu.fillSprite(TFT_BLACK);
    spriteMenu.setTextColor(highlight == 2 ? TFT_BLACK : TFT_YELLOW,
                            highlight == 2 ? TFT_YELLOW : TFT_BLACK);
    // Serial.println("Show Sun Rise/Set Times");
    spriteMenu.drawString("Show Sun Rise/Set Times", 0, 10, 4);
    spriteMenu.drawFastHLine(0, SPR_MENU_HEIGHT - 1, tft.width(), TFT_YELLOW);
    spriteMenu.pushSprite(0, 50);

    // Menu item 3: Show/Hide Moon
    spriteMenu.fillSprite(TFT_BLACK);
    spriteMenu.setTextColor(highlight == 3 ? TFT_BLACK : TFT_YELLOW,
                            highlight == 3 ? TFT_YELLOW : TFT_BLACK);
    sprintf(chBuffer, "%s Moon (m%03i.jpg)", showMoon ? "Hide" : "Show",
            Phase);
    // Serial.println(chBuffer);
    spriteMenu.drawString(chBuffer, 0, 10, 4);
    spriteMenu.drawFastHLine(0, SPR_MENU_HEIGHT - 1, tft.width(), TFT_YELLOW);
    spriteMenu.pushSprite(0, 90);

    // Menu item 4: Return
    spriteMenu.fillSprite(TFT_BLACK);
    spriteMenu.setTextColor(highlight == 4 ? TFT_BLACK : TFT_YELLOW,
                            highlight == 4 ? TFT_YELLOW : TFT_BLACK);
    // Serial.println("Return");
    spriteMenu.drawString("Return", 0, 10, 4);
    spriteMenu.drawFastHLine(0, SPR_MENU_HEIGHT - 1, tft.width(), TFT_YELLOW);
    spriteMenu.pushSprite(0, 130);

    // Handle bottom button (move highlight)
    if (digitalRead(bottomButton) == BUTTON_PRESSED) {
      delay(50);
      if (digitalRead(bottomButton) == BUTTON_PRESSED) {
        highlight++;
        if (highlight > 4) highlight = 1;
        menuHide = millis() + MENU_HIDE_TIME;
      }
      while (digitalRead(bottomButton) == BUTTON_PRESSED);
    }
    // Handle top button (execute selection)
    if (digitalRead(topButton) == BUTTON_PRESSED) {
      delay(50);
      if (digitalRead(topButton) == BUTTON_PRESSED) {
        while (digitalRead(topButton) == BUTTON_PRESSED);

        switch (highlight) {
          case 1:  // Show Moon Phase Dates
            ShowFuturePhases();  // now uses AdjustedMoonAngle + MoonPhaseLabel
            while ((digitalRead(topButton) == BUTTON_NOT_PRESSED) &&
                   (digitalRead(bottomButton) == BUTTON_NOT_PRESSED));
            while ((digitalRead(topButton) == BUTTON_PRESSED) ||
                   (digitalRead(bottomButton) == BUTTON_PRESSED));
            return;

          case 2:  // Show Sun Rise/Set Times
            showSunEvent();
            while ((digitalRead(topButton) == BUTTON_NOT_PRESSED) &&
                   (digitalRead(bottomButton) == BUTTON_NOT_PRESSED));
            while ((digitalRead(topButton) == BUTTON_PRESSED) ||
                   (digitalRead(bottomButton) == BUTTON_PRESSED));
            return;

          case 3:  // Toggle moon visibility
            showMoon = !showMoon;
            Serial.printf("Moon will%s be shown.\r\n", showMoon ? "" : " not");
            while ((digitalRead(topButton) == BUTTON_PRESSED) ||
                   (digitalRead(bottomButton) == BUTTON_PRESSED));
            return;

          case 4:  // Return
          default:
            return;
        }
      }
      menuHide = millis() + MENU_HIDE_TIME;
    }
  }
}
/*******************************************************************************************/
void setHourBrightness()
/*******************************************************************************************/
{
  preferences.begin("Hourlys", RO_MODE);

  // If this hour has not been set, 1000 will be returned.  If it is
  //  and it is late, turn off the display.  It can be turned back on
  //  if anyone is awake and want to set it to be on for the hour.
  sprintf(chHour, "%d", iHour);
  tftBL_Lvl = preferences.getInt(chHour, 1000);  // Never been set?
  Serial.printf("%02i:%02i:%02i - Read brightness level for hour %i of %i\r\n",
                iHour, iMin, iSec, iHour, tftBL_Lvl);
  preferences.end();

  SleepTime = xIN_RANGE(iHour, SleepHour, WakeupHour);
#if defined DO_DEBUG_PRINTS
  Serial.print("In sleep time? ");
  Serial.println(SleepTime ? "Yes" : "No");
#endif
  // If unchanged value still in there, pick default value.
  // If less than 500 then user set a value, let it be.
  if (tftBL_Lvl > 500) {  // Is it unchanged?
    if (SleepTime)
      tftBL_Lvl = 0;
    else
      tftBL_Lvl = defaultBright;
  }

  ledcWrite(TFT_BL, tftBL_Lvl);  // Activate whatever was decided on.
  Serial.printf("%02i:%02i:%02i - Brightness level for hour %i set to %i\r\n",
                iHour, iMin, iSec, iHour, tftBL_Lvl);
}
/*******************************************************************************************/
void SaveOptions()
/*******************************************************************************************/
{
  // On the modulo 10 minute, see if saving the brightness value is needed.
  // Also on the next to last second of the hour.
  if ((iMin > 0 && iMin % 10 == 0 && iSec == 0) ||
      (iMin == 59 && iSec == 58)) {
    preferences.begin("Hourlys", RW_MODE);
    sprintf(chHour, "%d", iHour);
    nTemp = preferences.getInt(chHour, defaultBright);
    if (nTemp != tftBL_Lvl) {
      preferences.putInt(chHour, tftBL_Lvl);
      Serial.printf("%02i:%02i:%02i - Just saved BL level for hour %02i: %02i\r\n",
                    iHour, iMin, iSec, iHour, tftBL_Lvl);
    }
    preferences.end();
  }
}
/*******************************************************************************************/
void printVers()
/*******************************************************************************************/
{
  int      lastDot, lastV;
  String   sTemp;

  // Serial.println(__FILENAME__);  // Same as __FILE__
  sTemp = String(__FILE__);
  // Get rid of the trailing .ino tab name. In this case, "\Utilities.ino"
  sTemp = sTemp.substring(0, sTemp.lastIndexOf("\\"));
  Serial.print("Running from: "); Serial.println(sTemp);

  sTemp = String(__FILE__);  // Start again for the version number.
  lastDot = sTemp.lastIndexOf(".");
  if (lastDot > -1) {  // Found a dot.  Thank goodness!
    lastV = sTemp.lastIndexOf("v");  // Find start of version number
    if (lastV > -1) {  // Oh, good, found version number, too
      sVer = sTemp.substring(lastV + 1, lastDot); // Pick up version number
      lastV = sVer.lastIndexOf("\\");
      if (lastV > -1) sVer = sVer.substring(0, lastV);
    } else {
      sVer = "0.00";  // Unknown version.
    }
  } else {
    sVer = "n/a";  // Something badly wrong here!
  }
  Serial.print("Version " + sVer + ", ");
  Serial.printf("Compiled on %s at %s.\r\n", __DATE__, __TIME__);
}
/*******************************************************************************************/
void AddStars()
/*******************************************************************************************/
{
  static int timeForStars = 0;

  // y value is optional (default is 0, so no up/down scrolling here.
  // We stand on our rights!).
  spriteSF_Base.scroll(-1);  // Scroll the entire starfield left by one pixel.

  // Was 3 then 1, now 2.  Trying to get the right starfield look.
  if (timeForStars++ == 2) {
    timeForStars = 0;
    // Redraw new stars appearing on the right

    // Notes on the following for loop:
    // I took out the final color so it will use whatever is around the dot to be put in.
    // That means that the alpha blend will use whatever is there instead of forcing black.
    // If a new star goes in right next to another one, it will see some white as well as
    //  some black.  So alpha blend can do its job properly. As it should be!
    //
    // Also note:
    // I made the spriteSF_Base wider than the spriteSF (SF stands for star field). Then
    //  I make new stars on the right side of spriteSF_Base but they can't be seen yet.
    // Later, they scroll into view as if appearing in a window, as it should be.  The
    //  same effect happens when a star scrolls out from behind the disk of the moon.  It
    //  is occluded behind the moon then scrolls back into view on the left side of the
    //  disk as the star field scrolls left.  As it should be!
    count = random(3);  // 0, 1 or 2 stars will be created this pass.
    for (int i = 0; i < count; i++) {  // Few new stars each frame (maybe)
      brightness = random(155) + 100;   // Brightness range from 100 to 255.
      // Serial.printf("Brightness %i ", brightness);

      // colorChoice = 0, nothing
      // colorChoice > 0 && colorChoice < 5, white - 4 chances
      // colorChoice > 4 && colorChoice < 7, blue - 2 chances
      // colorChoice = 7, red = 1 chance
      // This gives a ratio of 4 white to 2 blue to 1 red.

      colorChoice = random(8);

      // In the following, the horizontal placement is width - 4 so that stars won't be
      //  placed hanging off of the edge of the sprite and, therefore, coming out with
      //  their right edge being a straight line.  That's not nice!
      //  I prefer round circles.  They're the best kind!

      if (colorChoice > 0 && colorChoice < 5) {
        //        spriteSF_Base.fillSmoothCircle(spriteSF_Base.width() - 4,
        spriteSF_Base.fillSmoothCircle(spriteSF_Base.width() - random(4, 8),
                                       random(spriteSF_Base.height()), random(3),
                                       RGB565(brightness, brightness, brightness));
      }
      if (colorChoice > 4 && colorChoice < 7) {  // A 3 to 6 will put in a blue
        spriteSF_Base.fillSmoothCircle(spriteSF_Base.width() - random(4, 8),
                                       random(spriteSF_Base.height()), random(3),
                                       RGB565(204, 211, 255));  // Little bit Blue.
      }
      else if (colorChoice == 7) {  // Even more rare, a 3 making a redish/pinkish dot
        spriteSF_Base.fillSmoothCircle(spriteSF_Base.width() - random(4, 8),
                                       random(spriteSF_Base.height()), random(3),
                                       RGB565(255, 211, 204));  // Little bit Red.
      }
    }
  }
}
/*******************************************************************************************/
void HandleSerialInput()
/*******************************************************************************************/
{
  if (!Serial.available()) return;

  int i, iHTemp;

  char input = Serial.read();
  input = toupper(input);

  // Ignore carriage return and newline entirely
  if (input == '\r' || input == '\n') return;

  Serial.printf("User input %c\r\n", input);

  switch (input) {
    case 'D':
      Serial.printf("Initial tftBL_Lvl is %d\r\n", tftBL_Lvl);
      if (tftBL_Lvl == 0) {
        Serial.println("Turning screen on.");
        tft.writecommand(ST7789_DISPON);  // Turn on display hardware.
        sprintf(chHour, "%d", iHour);
        preferences.begin("Hourlys", RO_MODE);
        // If this hour has not been set, 1000 will be returned.  If it is
        //  and it is late, turn off the display.  It can be turned back on
        //  if anyone is awake and want to set it to be on for the hour.
        tftBL_Lvl = preferences.getInt(chHour, 1000);  // Never been set?
        preferences.end();
        Serial.printf("Brightness value for hour %d is %d\r\n",
                      iHour, tftBL_Lvl);
        if (tftBL_Lvl > 500) {  // Is it unchanged?
          tftBL_Lvl = defaultBright;
        }
        prevBL_Lvl = tftBL_Lvl;
        ledcWrite(TFT_BL, tftBL_Lvl);  // Turn on the backlight
      } else {
        tft.fillScreen(TFT_BLACK);
        ledcWrite(TFT_BL, defaultBright);  // Activate whatever was decided on.
        delay(10);
        tft.setTextColor(TFT_YELLOW, TFT_BLACK);
        tft.setTextDatum(TC_DATUM);
        tft.drawString("By User request,", tft.width() / 2, dispLine2, 4);
        tft.drawString("turning off", tft.width() / 2, dispLine3, 4);
        tft.drawString("screen.", tft.width() / 2, dispLine4, 4);
        Serial.println("Turning screen off.");
        delay(3000);
        tft.fillScreen(TFT_BLACK);
        ledcWrite(TFT_BL, 0);  // Turn off the backlight
        tftBL_Lvl = 0;
        prevBL_Lvl = tftBL_Lvl;
        tft.writecommand(ST7789_DISPOFF);  // Turn off display hardware.
      }
      showInputOptions();
      break;

    case 'E':
      calcBothEclilpses();
      break;

    case 'B':
      preferences.begin("Hourlys", RO_MODE);
      for (i = 0; i < 24; i++) {
        sprintf(chHour, "%d", i);
        iHTemp = preferences.getInt(chHour, 1000);  // Never been set?
        Serial.printf("Brightness level for hour %2i is %4i\r\n", i, iHTemp);
      }
      preferences.end();
      showInputOptions();
      break;

    case 'P':
      Serial.printf("Picture loaded m%i.jpg\r\n", Phase);
      break;

    case 'M':
      showMoon = !showMoon;
      break;

    case '?':
      showInputOptionsFull();
      break;

    default:
      Serial.printf("*>> Unknown input '%c'!\r\n", input);
      showInputOptionsFull();
      break;
  }
}
/*******************************************************************************************/
void showInputOptions()
/*******************************************************************************************/
{
  Serial.println("Enter ? to see the full list of options.");
}
/*******************************************************************************************/
void showInputOptionsFull()
/*******************************************************************************************/
{
  Serial.println("Moon Phase & Sun Times, v" + sVer);
  Serial.println("Running from:"); Serial.println(__FILE__);
  Serial.print("Compiled on "); Serial.print(__DATE__);
  Serial.print(" at "); Serial.println(__TIME__);
  Serial.println("Enter D to turn on the display at default brightness or off.");
  Serial.println("Enter E Calculate and show upcoming sun and moon eclipses.");
  Serial.println("Enter B (testing) to see all Hourly brightness values on the Monitor.");
  Serial.println("Enter P (testing) to see loaded picture name (Info).");
  Serial.println("Enter M (testing) to hide/show the moon image.");
  Serial.println("Enter ? for this list.  Upper or Lower case OK.");
  Serial.println("If you make an unknown entry, this list is printed on the monitor.\r\n");
}
/*******************************************************************************************/
void showSunEvent()
/*******************************************************************************************/
{
  static time_t riseEpoch, setEpoch, upTime;
  static time_t dayLength;
  static int    iHour, iMin, iSec;
  static int    hours;
  static int    minutes;
  static int    seconds;
  static char   buf[100];

  tft.setTextDatum(TL_DATUM);
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, tft.width(), dispLine5, RGB565(150, 53, 73));
  time_t epoch = get_epoch_time();
  tft.setTextColor(TFT_WHITE, RGB565(150, 53, 73));

  time(&now);

  sr.calculate(latitude, longitude, now);  // Get all of the answers

  // Rise time
  riseEpoch = sr.riseTime;
  sunEvent_tm = localtime(&riseEpoch);
  strftime(chBuffer, sizeof(chBuffer), "%T", sunEvent_tm);
  tft.drawString("Sunrise at:", 4, dispLine1, 4);
  tft.drawString(chBuffer, 170, dispLine1, 4);
  Serial.printf("Sunrise: %s - ", chBuffer);

  setEpoch = sr.setTime;
  sunEvent_tm = localtime(&setEpoch);
  strftime(chBuffer, sizeof(chBuffer), "%T", sunEvent_tm);
  tft.drawString("Sunset  at:", 4, dispLine2, 4);
  tft.drawString(chBuffer, 170, dispLine2, 4);
  Serial.printf("Sun set: %s\r\n", chBuffer);

  // I know that it is a bit silly to put up an indication of whether the sun is
  //  visible or not, but it was available from the library and I had room left over
  //  so I put it in.  Or, you could just look out the window.  ;-))

  tft.drawString("Visible:", 4, dispLine4, 4);
  if (sr.isVisible)
    tft.drawString("Yes", 170, dispLine4, 4);
  else
    tft.drawString("No",  170, dispLine4, 4);

  // I am being cheated by the call to get these two epochs.  It returns the
  //  closest one and that may be today and it may be tomorrow.  So I just
  //  abs it and call it done.  It might mean that there is a minute difference
  //  from the real day length but with sunset and civil sunset, it is all a bit
  //  of a random time, anyway.  So.... get over it!

  tft.drawString("Day Length:", 4, dispLine3, 4);
  // Replace ':' with 'h ' and append 'm'
  //  day_length.replace(":", "h ");
  //  day_length += "m";

  //  int sscanfHours, sscanfMins;
  if (sscanf(day_length, "%d:%d", &sscanfHours, &sscanfMins) == 2)
    snprintf(chBuffer, sizeof(chBuffer), "%dh %dm", sscanfHours, sscanfMins);
  else
    snprintf(chBuffer, sizeof(chBuffer), "Undefined");
  tft.drawString(chBuffer, 170, dispLine3, 4);

  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("Press either button to return.", 1, dispLine6, 4);
}
/*******************************************************************************************/
void initTime()
/*******************************************************************************************/
{
#define NTP_SERVERS "time.google.com", \
  "pool.ntp.org", "216.239.35.0"

  sntp_set_sync_interval(sNTP_UpdTime);  // 1 minute.
  Serial.printf("sNTP_UpdTime now set to %d ms.\r\n", sNTP_UpdTime);
  sntp_set_sync_mode(SNTP_SYNC_MODE_IMMED);
  sntp_set_time_sync_notification_cb(timeSyncCallback);

#if defined(CONFIG_FOR_JOE)
  configTzTime("PST8PDT,M3.2.0,M11.1.0", NTP_SERVERS);
#else
  configTzTime("PHT-8", NTP_SERVERS);
#endif

  Serial.print("Waiting for correct time...\r\n"); delay(5000);
  while (!TS_Epoch); // Wait for time hack.

  time(&UTC);
  strftime(chBuffer, sizeof(chBuffer), "%Y", localtime(&UTC));
  iYear = atoi(chBuffer);
  int iLooper = 0;
  while (iYear < 2025) {
    Serial.printf("iYear %d\r\n", iYear);
    Serial.print(".");
    time(&UTC);
    strftime (chBuffer, 100, "%Y", localtime(&UTC));
    iYear = atoi(chBuffer);
    if (iLooper++ > 30) {
      Serial.println("\r\nCannot get time set. Rebooting.");
      //      ESP.restart();  // Claude fix
      if (iLooper % 5 == 0) {
        Serial.println("Restarting sNTP to issue new request.");
        sntp_restart();
      }
    }
    delay(5000);
  }
  Serial.println();
  spriteBG.setTextDatum(TL_DATUM);
}
/*******************************************************************************************/
void timeSyncCallback(struct timeval * tv)
/*******************************************************************************************/
{
  //  struct timeval {  // Instantiated as "*tv"
  //    Number of whole seconds of elapsed time.
  //   time_t      tv_sec;
  //    Number of microseconds of rest of elapsed time minus tv_sec.
  //     Always less than one million.
  //   long int    tv_usec;
  Serial.print("** > Time Sync Received at ");
  Serial.print(ctime(&tv->tv_sec));  // cTime should not but adds a \r\n\r
  TS_Epoch = tv->tv_sec;
  Serial.println();  // To make PuTTY happy.

  if (sNTP_UpdTime == sNTP_UpdTime2) {
    sNTP_UpdTime = sNTP_UpdTime3;
    sntp_set_sync_interval(sNTP_UpdTime);  // 1 minute, then 2, then 12 hours.
    // sntp_set_sync_mode(SNTP_SYNC_MODE_SMOOTH);  // Not worth the overhead!
    Serial.printf("sNTP_UpdTime now set to %d ms.\r\n", sNTP_UpdTime);
    esp_sntp_stop(); esp_sntp_init();
  }
  if (sNTP_UpdTime == sNTP_UpdTime1) {
    sNTP_UpdTime = sNTP_UpdTime2;
    sntp_set_sync_interval(sNTP_UpdTime);  // 1 minute, then 2, then 2 hours.
    Serial.printf("sNTP_UpdTime now set to %d ms.\r\n", sNTP_UpdTime);
    esp_sntp_stop(); esp_sntp_init();
  }
}
/*******************************************************************************************/
String MoonPhaseLabel(int angle)
/*******************************************************************************************/
{
  if (iIN_RANGE(angle, 355,   5)) return TXT_MOON_NEW;
  else if (iIN_RANGE(angle,   6,  84)) return TXT_MOON_WAXING_CRESCENT;
  else if (iIN_RANGE(angle,  85,  95)) return TXT_MOON_FIRST_QUARTER;
  else if (iIN_RANGE(angle,  96, 174)) return TXT_MOON_WAXING_GIBBOUS;
  else if (iIN_RANGE(angle, 175, 185)) return TXT_MOON_FULL;
  else if (iIN_RANGE(angle, 186, 264)) return TXT_MOON_WANING_GIBBOUS;
  else if (iIN_RANGE(angle, 265, 275)) return TXT_MOON_THIRD_QUARTER;
  else if (iIN_RANGE(angle, 276, 354)) return TXT_MOON_WANING_CRESCENT;
  return "Unknown Phase (angle=" + String(angle) + ")";
}
/*******************************************************************************************/
// Print image information to the serial port (optional)
/*******************************************************************************************/
void jpegInfo() {
  Serial.println(F("==============="));
  Serial.println(F("JPEG image info"));
  Serial.println(F("==============="));
  Serial.print(F(  "Width      :")); Serial.println(JpegDec.width);
  Serial.print(F(  "Height     :")); Serial.println(JpegDec.height);
  Serial.print(F(  "Components :")); Serial.println(JpegDec.comps);
  Serial.print(F(  "MCU / row  :")); Serial.println(JpegDec.MCUSPerRow);
  Serial.print(F(  "MCU / col  :")); Serial.println(JpegDec.MCUSPerCol);
  Serial.print(F(  "Scan type  :")); Serial.println(JpegDec.scanType);
  Serial.print(F(  "MCU width  :")); Serial.println(JpegDec.MCUWidth);
  Serial.print(F(  "MCU height :")); Serial.println(JpegDec.MCUHeight);
  Serial.println(F("==============="));
}
/*******************************************************************************************/
time_t get_epoch_time()
/*******************************************************************************************/
{
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec;
}
///*******************************************************************************************/
//void HourDance()
///*******************************************************************************************/
//{
//  // Do HourDance after updating the display to xx:00:00
//  doThis(4) {
//    tft.invertDisplay(false); delay(200);
//    tft.invertDisplay(true); delay(200);
//  }
//}
/*****************************************************************************
  HourDance - short full-screen animations played on the hour.

  Every dance is TIME-BASED: it is given a duration and paced to fit it, and
  there is a hard stop (DANCE_MAX_MS) so nothing can run past ~5 seconds even
  if the display is slower than expected.

  0  4 inversions                 12 Double spiral
  1  Collapse / rainbow revive    13 Sparkle field
  2  Ripple rings out, then in    14 Rainbow curtain opens and closes
  3  Corner pinwheel              15 Scrolling gradient
  4  Pulsing rectangle bands      16 Bouncing paint balls          (new)
  5  Spiral                       17 Data rain                     (new)
  6  Rainbow bars + scroll        18 Plasma                        (new)
  7  Starburst colour wheel       19 Radar sweep                   (new)
  8  Checkerboard flash           20 Equalizer                     (new)
  9  BONG                         21 Fireworks                     (new)
  10 Target collapse + iris out   22 Rainbow worm                  (new)
  11 Tunnel

  This file does not use doThis() or rainbowColorMode1() - it has its own
  smooth hue table (dHue) - so it only needs: tft (TFT_eSPI), and for dance 9
  ofr, spriteDate, safeLoadOFR_Font() and BritanicBoldTTF as before.
*****************************************************************************/

#define NUM_HOUR_DANCES  23      // dances 0..22: call HourDance(random(NUM_HOUR_DANCES))
#define DANCE_MAX_MS     4700    // hard stop for any dance

static const float D2R = 0.017453293f;

// ---------------------------------------------------------------------------
//  Helpers
// ---------------------------------------------------------------------------
static uint16_t dHueTab[360];
static bool     dHueReady = false;
static uint32_t dTall = 0;       // start of the whole dance
static uint32_t dTph  = 0;       // start of the current phase

static void dBuildHueTab()
{
  for (int i = 0; i < 360; i++) {
    float   hh = i / 60.0f;
    int     s  = (int)hh;
    uint8_t t  = (uint8_t)(255 * (hh - s));
    uint8_t q  = 255 - t;
    uint8_t r, g, b;
    switch (s) {
      case 0:  r = 255; g = t;   b = 0;   break;
      case 1:  r = q;   g = 255; b = 0;   break;
      case 2:  r = 0;   g = 255; b = t;   break;
      case 3:  r = 0;   g = q;   b = 255; break;
      case 4:  r = t;   g = 0;   b = 255; break;
      default: r = 255; g = 0;   b = q;   break;
    }
    dHueTab[i] = tft.color565(r, g, b);
  }
  dHueReady = true;
}

static inline uint16_t dHue(int deg)          // smooth rainbow, any int accepted
{
  deg %= 360;
  if (deg < 0) deg += 360;
  return dHueTab[deg];
}

static inline void     dStart() {
  dTall = dTph = millis();  // Total time for the dance to last
}

static inline void     dPhase() {
  dTph = millis();          // Time for this phase of the dance to last
}

static inline uint32_t dEl()    {
  return millis() - dTph;   // How much more time is left in this phase
}

static inline bool     dTimeLeft(uint32_t dur)
{
  return ((millis() - dTall) < DANCE_MAX_MS) && (dEl() < dur);  // Return total time left.
}

// How many of 'total' steps should be finished by now so that the effect
// spans 'dur' ms.  Returns -1 when the hard time limit has been reached.
static int dTarget(uint32_t dur, int total)
{
  if ((millis() - dTall) > DANCE_MAX_MS) return -1;
  uint32_t e = dEl();
  if (e >= dur) return total;
  return (int)(((uint64_t)e * total) / dur);
}

// PACED(N, DUR, i) { ... }  runs the body for i = 0..N-1, spread evenly over
// DUR milliseconds (waits if drawing is fast, catches up if it is slow).
#define PACED(N, DUR, I)                                                      \
  for (int _d = 0, _t = 0; _d < (N) && (_t = dTarget((DUR), (N))) >= 0;       \
       _d = _t)                                                               \
    if (_t == _d) delay(1);                                                   \
    else for (int I = _d; I < _t; I++)

static void dHold(uint32_t ms)  // Wait until a deadline time
{
  uint32_t t0 = millis();
  while ((millis() - t0) < ms && (millis() - dTall) < DANCE_MAX_MS) delay(5);
}

// Strip of a corner triangle between "distance" a and b (pinwheel, dance 3)
static void dStrip(int x0, int y0, int sx, int sy, int a, int b, uint16_t c)
{
  tft.fillTriangle(x0 + sx * b, y0, x0, y0 + sy * b, x0 + sx * a, y0, c);
  tft.fillTriangle(x0, y0 + sy * b, x0, y0 + sy * a, x0 + sx * a, y0, c);
}

// Filled pie slice from the centre (dances 7, 19)
static void dWedge(int cx, int cy, float a0, float a1, int R, uint16_t c)
{
  float r0 = a0 * D2R, r1 = a1 * D2R;
  tft.fillTriangle(cx, cy,
                   cx + (int)lroundf(cosf(r0) * R), cy + (int)lroundf(sinf(r0) * R),
                   cx + (int)lroundf(cosf(r1) * R), cy + (int)lroundf(sinf(r1) * R), c);
}

// Area between an outer and an inner rectangle (dance 4)
static void dFrameBand(int ox, int oy, int ow, int oh,
                       int ix, int iy, int iw, int ih, uint16_t c)
{
  tft.fillRect(ox, oy, ow, iy - oy, c);                          // top
  tft.fillRect(ox, iy + ih, ow, (oy + oh) - (iy + ih), c);      // bottom
  tft.fillRect(ox, iy, ix - ox, ih, c);                          // left
  tft.fillRect(ix + iw, iy, (ox + ow) - (ix + iw), ih, c);      // right
}

// Rectangular ring of thickness t, 'in' pixels in from the screen edge (dance 11)
static void dRing(int in, int t, uint16_t c)
{
  int iw = tft.width()  - 2 * in;
  int ih = tft.height() - 2 * in;
  tft.fillRect(in, in, iw, t, c);
  tft.fillRect(in, in + ih - t, iw, t, c);
  if (ih - 2 * t > 0) {
    tft.fillRect(in, in + t, t, ih - 2 * t, c);
    tft.fillRect(in + iw - t, in + t, t, ih - 2 * t, c);
  }
}

// One firework spark (dance 21).  Same args => same pixels, so it can be erased.
static void dSpark(int bx, int by, int s, int sp, int k, int rad, uint16_t c)
{
  float a = s * 6.2831853f / sp;
  int   r = k * 4;
  tft.fillCircle(bx + (int)(cosf(a) * r), by + (int)(sinf(a) * r) + (k * k) / 30, rad, c);
}

// Zig-zag bolt through n points: a 1-pixel core line with a glow line either side.
// Drawing it again with black for both colours erases it exactly.
static void dBolt(const int *x, const int *y, int n, uint16_t core, uint16_t glow)
{
  for (int i = 1; i < n; i++) {
    tft.drawLine(x[i - 1] - 1, y[i - 1], x[i] - 1, y[i], glow);
    tft.drawLine(x[i - 1] + 1, y[i - 1], x[i] + 1, y[i], glow);
    tft.drawLine(x[i - 1],     y[i - 1], x[i],     y[i], core);
  }
}
/*****************************************************************************/
void HourDance(int which)
/*****************************************************************************/
{
  int prevDatum = tft.getTextDatum();      // a plain local: saves the CURRENT datum

  if (!dHueReady) dBuildHueTab();
  dStart();

  const int w   = tft.width();
  const int h   = tft.height();
  const int cx  = w / 2;
  const int cy  = h / 2;
  const int off = random(360);                                   // new colours every hour
  const int maxR = (int)sqrtf((float)cx * cx + (float)cy * cy) + 2;   // centre to corner

  switch (which)
  {
    //------------------------------------------------------------------------
    case 0:   // Screen flashes negative 4 times (1.6 s)
      {
        Serial.println("0-HourDance: 4 Inversions");
        for (int i = 0; i < 4; i++) {
          tft.invertDisplay(false); delay(200);
          tft.invertDisplay(true);  delay(200);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 1:   // White outlines shrink to the centre, rainbow ones grow back (3.8 s)
      {
        Serial.println("1-HourDance: Collapsing and reviving rectangles");
        const int N = min(w, h) / 4;                 // rings 2 px apart
        dPhase();
        PACED(N, 1500, i) {
          int k = N - 1 - i;
          tft.drawRect(2 * i, 2 * i, w - 4 * i, h - 4 * i, dHue(k * 5 + off));
        }
        dPhase();
        PACED(N, 2000, i) {
          int k = N - 1 - i;
          tft.drawRect(2 * k, 2 * k, w - 4 * k, h - 4 * k, dHue(k * 5 + off));
        }
        dHold(300);
        break;
      }

    //------------------------------------------------------------------------
    case 2:   // Rainbow rings ripple out to the CORNERS, then close back in (4 s)
      {
        Serial.println("2-HourDance: Concentric Circles (Ripple Effect)");
        const int N = maxR / 4 + 1;
        dPhase();
        PACED(N, 2400, i) {
          uint16_t c = dHue(i * 5 + off);
          tft.drawCircle(cx, cy, i * 4, c);
          tft.drawCircle(cx, cy, i * 4 + 1, c);
        }
        dPhase();
        PACED(N, 1600, i) {                         // erase from the outside in
          int k = N - 1 - i;
          tft.drawCircle(cx, cy, k * 4, TFT_BLACK);
          tft.drawCircle(cx, cy, k * 4 + 1, TFT_BLACK);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 3:   // Diagonal bands sweep in from all four corners (3.9 s)
      {
        Serial.println("3-HourDance: Corner pinwheel");
        const int step = 10;
        const int N = (w + h) / 2 / step + 1;
        dPhase();
        PACED(N, 3400, i) {
          int a = i * step, b = a + step + 1;
          uint16_t c = dHue(i * 360 / N + off);
          dStrip(0,     0,     1,  1, a, b, c);
          dStrip(w - 1, 0,    -1,  1, a, b, c);
          dStrip(0,     h - 1, 1, -1, a, b, c);
          dStrip(w - 1, h - 1, -1, -1, a, b, c);
        }
        dHold(500);
        break;
      }

    //------------------------------------------------------------------------
    case 4:   // Rainbow bands grow from the centre, then a second wave sweeps back in (3.8 s)
      {
        Serial.println("4-HourDance: Pulsing rectangle bands");
        const int N = 40;
        dPhase();
        PACED(N, 1900, i) {
          int k = i + 1;
          int ow = w * k / N, oh = h * k / N;
          int iw = w * i / N, ih = h * i / N;
          dFrameBand(cx - ow / 2, cy - oh / 2, ow, oh,
                     cx - iw / 2, cy - ih / 2, iw, ih, dHue(k * 9 + off));
        }
        dPhase();
        PACED(N, 1900, i) {
          int k = N - i;                            // N .. 1, outside in
          int ow = w * k / N, oh = h * k / N;
          int iw = w * (k - 1) / N, ih = h * (k - 1) / N;
          dFrameBand(cx - ow / 2, cy - oh / 2, ow, oh,
                     cx - iw / 2, cy - ih / 2, iw, ih, dHue(k * 9 + off + 180));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 5:   // Two rainbow spirals, 180 degrees apart, wind out to the corners (3.8 s)
      {
        Serial.println("5-HourDance: Spiral Sweep");
        const int K = 1440;                         // 2 degrees per step = 8 turns
        dPhase();
        PACED(K, 3800, k) {
          float a  = k * 2.0f * D2R;
          float r  = (float)k * maxR / K;
          int   dx = (int)(cosf(a) * r);
          int   dy = (int)(sinf(a) * r);
          tft.fillCircle(cx + dx, cy + dy, 5, dHue(k / 2 + off));
          tft.fillCircle(cx - dx, cy - dy, 5, dHue(k / 2 + 180 + off));   // the opposite arm
        }
        break;
      }

    //------------------------------------------------------------------------
    case 6:   // Wide rainbow bars wipe in, then the whole rainbow scrolls (4.2 s)
      {
        Serial.println("6-HourDance: Vertical Bars Pulse");
        const int NB = 40;                          // 40 bars x 9 degrees = one rainbow
        dPhase();
        PACED(NB, 1400, i)
        tft.fillRect(i * w / NB, 0, (i + 1) * w / NB - i * w / NB, h, dHue(i * 9 + off));
        dPhase();
        while (dTimeLeft(2800)) {
          int shift = (int)(dEl() * 360UL / 1000UL);
          for (int i = 0; i < NB; i++)
            tft.fillRect(i * w / NB, 0, (i + 1) * w / NB - i * w / NB, h,
                         dHue(i * 9 + off + shift));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 7:   // Rainbow colour wheel fans out from the centre, then spins (3.6 s)
      {
        Serial.println("7-HourDance: Starburst");
        const int NW = 72;                          // 5 degree wedges
        const int R  = maxR + 10;
        dPhase();
        PACED(NW, 2200, i)
        dWedge(cx, cy, i * 5.0f, i * 5.0f + 5.5f, R, dHue(i * 5 + off));
        dPhase();
        while (dTimeLeft(1400)) {
          int shift = (int)(dEl() * 360UL / 1400UL);
          for (int i = 0; i < NW; i++)
            dWedge(cx, cy, i * 5.0f, i * 5.0f + 5.5f, R, dHue(i * 5 + off + shift));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 8:   // Checkerboard that flips and changes colour every frame (3.6 s)
      {
        Serial.println("8-HourDance: Checkerboard Flash");
        const int size = w / 16;
        const int cols = (w + size - 1) / size;
        const int rows = (h + size - 1) / size;
        int frame = 0;
        dPhase();
        while (dTimeLeft(3600)) {
          for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++) {
              bool on = (((r + c + frame) & 1) == 0);
              tft.fillRect(c * size, r * size, size, size,
                           on ? dHue((c + r) * 30 + frame * 45 + off) : TFT_BLACK);
            }
          frame++;
          delay(150);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 9:   // "BONG" strikes red, green, blue and fades each time (3.6 s)
      {
        // Serial.println("9-HourDance: The Big Bong");
        // safeLoadOFR_Font("BritanicBoldTTF", BritanicBoldTTF,
        //                  sizeof(BritanicBoldTTF), __LINE__, __func__);
        // ofr.setDrawer(tft);                         // draw straight onto the screen
        //
        // // Shrink the font until "BONG" fits the screen width
        // int fs = 170;
        // ofr.setFontSize(fs);
        // while (fs > 30 && ofr.getTextWidth("BONG") > w - 20) {
        //   fs -= 10;
        //   ofr.setFontSize(fs);
        // }
        // int tw = ofr.getTextWidth("BONG");
        // int th = ofr.getTextHeight("BONG");
        // int y  = cy - th / 2;                       // vertically centred
        // int x0 = cx - tw / 2;
        //
        // dPhase();
        // while (dTimeLeft(3600)) {
        //   uint32_t e = dEl();
        //   int phase = (int)(e / 1200);              // 0 red, 1 green, 2 blue
        //   int fade  = 255 - (int)((e % 1200) * 255 / 1200);
        //   uint16_t col = (phase == 0) ? tft.color565(fade, 0, 0)
        //                  : (phase == 1) ? tft.color565(0, fade, 0)
        //                  : tft.color565(0, 0, fade);
        //   tft.fillRect(x0 - 10, y - 10, tw + 20, th + 20, TFT_BLACK);  // clear old frame
        //   ofr.setFontColor(col);
        //   ofr.setCursor(cx, y);
        //   ofr.cprintf("BONG");
        //   delay(40);
        // }
        // ofr.setDrawer(spriteDate);                  // back to date display
        // break;
        // Original 9
        static int fade;
        static uint16_t color;

        tft.setTextDatum(MC_DATUM);   // REVIEW: affects tft text, not ofr.

        Serial.println("9-HourDance: The Big Bong");

        int h = tft.height();
        int cy = h / 2;

        safeLoadOFR_Font("BritanicBoldTTF", BritanicBoldTTF,
                         sizeof(BritanicBoldTTF), __LINE__, __func__);
        // REVIEW: At size 200, check ofr.getTextWidth("BONG") fits in 480 px.
        //         Your note says "No text just boxes" - try a smaller size
        //         first to see whether it is a size / cache problem.
        ofr.setFontSize(h / 2);
        ofr.setDrawer(tft);           // Draw straight onto the screen.

        int textH = ofr.getTextHeight("BONG", ofr.getFontSize());
        int y = cy - textH / 2;       // Vertically centred.

        // Fade loops
        for (fade = 255; fade >= 0; fade -= 20) {
          color = tft.color565(fade, 0, 0);
          ofr.setFontColor(color);
          ofr.setCursor(w / 2, y);
          ofr.cprintf("BONG");
          delay(50);
        }
        for (fade = 255; fade >= 0; fade -= 20) {
          color = tft.color565(0, fade, 0);
          ofr.setFontColor(color);
          ofr.setCursor(w / 2, y);
          ofr.cprintf("BONG");
          delay(50);
        }
        for (fade = 255; fade >= 0; fade -= 20) {
          color = tft.color565(0, 0, fade);
          ofr.setFontColor(color);
          ofr.setCursor(w / 2, y);
          ofr.cprintf("BONG");
          delay(50);
        }

        // ofr.setDrawer(spriteDate);   // back to date display
        tft.setTextDatum(prevDatum); // restore
        break;
      }

    //------------------------------------------------------------------------
    case 10:  // Rainbow target collapses to the centre, then a black iris opens (3.8 s)
      {
        Serial.println("10-HourDance: Target collapse and iris");
        const int N = maxR / 8 + 1;
        dPhase();
        PACED(N, 2200, i) {                      // biggest disc first, so bands show
          int k = N - 1 - i;
          tft.fillCircle(cx, cy, k * 8, dHue(k * 10 + off));
        }
        dPhase();
        PACED(N, 1600, i)
        tft.fillCircle(cx, cy, i * 8, TFT_BLACK);
        break;
      }

    //------------------------------------------------------------------------
    case 11:  // Rainbow tunnel: boxes nest inward, then colour flows down the tunnel (4.2 s)
      {
        Serial.println("11-HourDance: Tunnel");
        const int T  = 8;
        const int NR = min(w, h) / 2 / T;
        dPhase();
        PACED(NR, 1200, i)
        dRing(i * T, T, dHue(i * 18 + off));
        dPhase();
        while (dTimeLeft(3000)) {
          int shift = (int)(dEl() * 360UL / 1000UL);
          for (int i = 0; i < NR; i++)
            dRing(i * T, T, dHue(i * 18 - shift + off));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 12:  // Two spiral arms that now reach the corners (3.9 s)
      {
        Serial.println("12-HourDance: Double Spiral");
        const int K = 900;                          // 2 degrees per step = 5 turns
        dPhase();
        PACED(K, 3900, k) {
          float a  = k * 2.0f * D2R;
          float r  = (float)k * maxR / K;
          int   dx = (int)(cosf(a) * r);
          int   dy = (int)(sinf(a) * r);
          tft.fillCircle(cx + dx, cy + dy, 5, dHue(k + off));
          tft.fillCircle(cx - dx, cy - dy, 5, dHue(k + 180 + off));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 13:  // Dense sparkle field (3.8 s)
      {
        Serial.println("13-HourDance: Sparkle Field");
        dPhase();
        while (dTimeLeft(3800)) {
          for (int n = 0; n < 12; n++) {
            uint16_t c = (random(8) == 0) ? TFT_WHITE : dHue(random(360));
            tft.fillCircle(random(w), random(h), random(1, 4), c);
          }
          delay(2);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 14:  // Smooth rainbow curtain opens from the centre, then closes from the edges (3.6 s)
      {
        Serial.println("14-HourDance: Rainbow Curtain");
        const int NB = 60;
        dPhase();
        PACED(NB / 2, 1600, i) {
          int bl = NB / 2 - 1 - i, br = NB / 2 + i;
          tft.fillRect(bl * w / NB, 0, (bl + 1) * w / NB - bl * w / NB, h, dHue(bl * 6 + off));
          tft.fillRect(br * w / NB, 0, (br + 1) * w / NB - br * w / NB, h, dHue(br * 6 + off));
        }
        dHold(400);
        dPhase();
        PACED(NB / 2, 1600, i) {
          int bl = i, br = NB - 1 - i;
          tft.fillRect(bl * w / NB, 0, (bl + 1) * w / NB - bl * w / NB, h, TFT_BLACK);
          tft.fillRect(br * w / NB, 0, (br + 1) * w / NB - br * w / NB, h, TFT_BLACK);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 15:  // True top-to-bottom gradient that scrolls (3.8 s)
      {
        Serial.println("15-HourDance: Gradient Scroll");
        const int BAND = 4;
        const int NB   = h / BAND;
        dPhase();
        while (dTimeLeft(3800)) {
          int shift = (int)(dEl() * 360UL / 1200UL);
          for (int b = 0; b < NB; b++)
            tft.fillRect(0, b * BAND, w, BAND, dHue(b * 360 / NB + shift + off));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 16:  // Rainbow balls bounce around and paint the screen (4 s)
      {
        Serial.println("16-HourDance: Bouncing paint balls");
        const int NBALL = 5, BALLR = 12;
        float bx[NBALL], by[NBALL], vx[NBALL], vy[NBALL];
        for (int i = 0; i < NBALL; i++) {
          bx[i] = random(BALLR, w - BALLR);
          by[i] = random(BALLR, h - BALLR);
          vx[i] = random(30, 60) / 10.0f * (random(2) ? 1 : -1);
          vy[i] = random(30, 60) / 10.0f * (random(2) ? 1 : -1);
        }
        int frame = 0;
        dPhase();
        while (dTimeLeft(4000)) {
          for (int i = 0; i < NBALL; i++) {
            bx[i] += vx[i];
            by[i] += vy[i];
            if (bx[i] < BALLR)     {
              bx[i] = BALLR;
              vx[i] = -vx[i];
            }
            if (bx[i] > w - BALLR) {
              bx[i] = w - BALLR;
              vx[i] = -vx[i];
            }
            if (by[i] < BALLR)     {
              by[i] = BALLR;
              vy[i] = -vy[i];
            }
            if (by[i] > h - BALLR) {
              by[i] = h - BALLR;
              vy[i] = -vy[i];
            }
            tft.fillCircle((int)bx[i], (int)by[i], BALLR, dHue(frame * 3 + i * 72 + off));
          }
          frame++;
          delay(8);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 17:  // Green "data rain": continuous, every column at its own speed (4.2 s)
      {
        Serial.println("17-HourDance: Data rain");
        const int CW = 8, CH = 12;
        const int cols = min(w / CW, 64);
        int hy[64], tl[64], sp[64];
        const uint16_t HEAD = tft.color565(200, 255, 200);
        const uint16_t MID  = tft.color565(0, 220, 0);
        const uint16_t DIM  = tft.color565(0, 100, 0);
        tft.fillScreen(TFT_BLACK);
        for (int c = 0; c < cols; c++) {
          tl[c] = random(6, 18);                    // tail length in blocks
          sp[c] = random(55, 96);                   // % of frames this column moves
          hy[c] = CH * random(-6, h / CH + 8);      // heads spread over the whole screen at the start
          for (int q = 1; q < tl[c]; q++) {         // pre-draw each trail so rain is falling from frame 1
            int yy = hy[c] - q * CH;
            if (yy >= 0 && yy < h) tft.fillRect(c * CW, yy, CW - 1, CH - 1, (q < 3) ? MID : DIM);
          }
        }
        dPhase();
        while (dTimeLeft(4200)) {
          for (int c = 0; c < cols; c++) {
            if (random(100) >= sp[c]) continue;     // this column rests for a frame
            int x = c * CW;
            int y = hy[c];
            if (y >= 0 && y < h)                   tft.fillRect(x, y,          CW - 1, CH - 1, HEAD);
            if (y - CH >= 0 && y - CH < h)         tft.fillRect(x, y - CH,     CW - 1, CH - 1, MID);
            if (y - 3 * CH >= 0 && y - 3 * CH < h) tft.fillRect(x, y - 3 * CH, CW - 1, CH - 1, DIM);
            int ey = y - tl[c] * CH;                // erase the end of the tail
            if (ey >= 0 && ey < h)                 tft.fillRect(x, ey,         CW - 1, CH - 1, TFT_BLACK);
            hy[c] += CH;
            if (ey > h) {                           // trail fully gone: a new drop starts just above the top
              hy[c] = -CH * random(0, 8);
              tl[c] = random(6, 18);
              sp[c] = random(55, 96);
            }
          }
          delay(25);
        }
        break;
      }

    //------------------------------------------------------------------------
    //Plasma is a classic old-school demo effect, and this version is short because of two tricks.
    //
    //1. It's a coarse grid, not pixels. The screen is cut into 12×12 px cells (about 40×27 of them), and each cell gets one fillRect. That's roughly 1,000 draws per frame instead of 153,600 pixels, which is why it runs smoothly.
    //
    //2. Every cell gets one number from adding four sine waves. For the cell in column c and row r, v is the sum of:
    //
    //sinf(c*0.40 + t): vertical stripes that drift sideways.
    //sinf(r*0.50 - t*1.3): horizontal stripes that drift up and down.
    //sinf((c+r)*0.28 + t*0.7): diagonal stripes.
    //sinf(dist*0.45 - t*2): rings that expand from the centre, where dist is the cell's distance from the middle (sqrtf(dx*dx + dy*dy)).
    //
    //Each wave alone is a plain moving stripe pattern. Where crests line up, the sum is big, and where a crest meets a trough, it cancels. That interference is what produces the swirling, organic blobs. The four waves move at different speeds (1, 1.3, 0.7 and 2 times t), so the combined pattern doesn't visibly repeat.
    //
    //3. The sum picks a colour. v ranges from −4 to 4. Adding 4 and multiplying by 45 turns that into 0 to 360, a position on the colour wheel, and dHue() looks up the colour. Cells with similar sums get similar hues, so the colours blend smoothly.
    //
    //hs = dEl()/20 + off is added to the hue. It slowly rotates the whole palette (about 50° per second), so colours keep cycling, and off makes each hour start with different colours.
    //
    //Things to experiment with
    //
    //Cell size (CELL): 8 is finer but slower, and 16 is chunkier and faster.
    //Speed: change 0.0025 in t = dEl() * 0.0025f.
    //Stripe width: the small multipliers (0.40, 0.50, and so on) set it. Smaller numbers make wider, lazier blobs. The wavelength in cells is 2π divided by the number, so 0.40 gives about 16 cells, or about 190 px.
    //More colours at once: the sum of four unrelated waves clusters near the middle of its range, so the extremes are rare and you mostly see a slice of the wheel at any moment. Changing * 45.0f to * 70.0f spreads the colours across more of the wheel. It also makes the hue wrap around, which gives sharper banding.
    //Different shapes: delete a sinf(...) term or add a fifth. If you change the number of terms, adjust the (v + 4.0f) * 45.0f mapping. With three terms, v runs −3 to 3, so use (v + 3.0f) * 60.0f.
    //
    //The ring term is the one to play with first. Moving the centre (for example dx = c - cols * 0.3f) makes the rings come from a different spot, and it's a one-line change.
    case 18:  // Plasma (4.2 s)
      {
        Serial.println("18-HourDance: Plasma");
        const int CELL = 12;
        const int cols = (w + CELL - 1) / CELL;
        const int rows = (h + CELL - 1) / CELL;
        dPhase();
        while (dTimeLeft(4200)) {
          float t  = dEl() * 0.0025f;
          int   hs = (int)(dEl() / 20) + off;       // slow overall colour drift
          for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
              float dx = c - cols / 2.0f, dy = r - rows / 2.0f;
              float v = sinf(c * 0.40f + t) + sinf(r * 0.50f - t * 1.3f)
                        + sinf((c + r) * 0.28f + t * 0.7f)
                        + sinf(sqrtf(dx * dx + dy * dy) * 0.45f - t * 2.0f);
              tft.fillRect(c * CELL, r * CELL, CELL, CELL,
                           dHue((int)((v + 4.0f) * 45.0f) + hs));
            }
          }
        }
        break;
      }

    //------------------------------------------------------------------------
    case 19:  // Green radar sweep with a fading tail, two turns (4 s)
      {
        Serial.println("19-HourDance: Radar sweep");
        const int STEP = 6, TAIL = 6, FR = 120;     // 120 x 6 degrees = 2 turns
        const int R = maxR + 10;
        dPhase();
        PACED(FR, 4000, f) {
          float a = f * (float)STEP;
          dWedge(cx, cy, a - TAIL * STEP, a - TAIL * STEP + STEP + 0.5f, R, TFT_BLACK);
          for (int j = TAIL - 1; j >= 0; j--) {     // dimmest first so brighter overlaps
            int g = 255 - j * 220 / TAIL;
            dWedge(cx, cy, a - j * STEP, a - j * STEP + STEP + 0.5f, R, tft.color565(0, g, 0));
          }
        }
        break;
      }

    //------------------------------------------------------------------------
    case 20:  // Rainbow equalizer bars (4.2 s)
      {
        Serial.println("20-HourDance: Equalizer");
        const int NBAR = 24;
        const int bw = w / NBAR;
        int hgt[NBAR], tgt[NBAR];
        for (int i = 0; i < NBAR; i++) {
          hgt[i] = 0;
          tgt[i] = 0;
        }
        int frame = 0;
        dPhase();
        while (dTimeLeft(4200)) {
          if (frame % 6 == 0)
            for (int i = 0; i < NBAR; i++) tgt[i] = random(h / 8, h - 10);
          for (int i = 0; i < NBAR; i++) {
            int d = (tgt[i] - hgt[i]) / 3;
            if (d == 0 && tgt[i] != hgt[i]) d = (tgt[i] > hgt[i]) ? 1 : -1;
            int nh = hgt[i] + d;
            int x  = i * bw;
            if (nh > hgt[i])
              tft.fillRect(x, h - nh, bw - 3, nh - hgt[i], dHue(i * 15 + off));
            else if (nh < hgt[i])
              tft.fillRect(x, h - hgt[i], bw - 3, hgt[i] - nh, TFT_BLACK);
            hgt[i] = nh;
          }
          frame++;
          delay(20);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 21:  // Fireworks: up to 5 bursts at once, faster and more of them (about 4.3 s)
      {
        Serial.println("21-HourDance: Fireworks");
        const int MAXB = 5, SP = 24, KMAX = 22;
        int bx[MAXB], by[MAXB], bk[MAXB], bh[MAXB];     // bk = burst stage, 0 = slot idle
        for (int i = 0; i < MAXB; i++) bk[i] = 0;
        dPhase();
        while (dTimeLeft(4300)) {
          bool any = false;
          for (int i = 0; i < MAXB; i++) {
            if (bk[i] == 0) {                            // idle slot: maybe launch a new burst
              if (dTimeLeft(3400) && random(100) < 30) {
                bx[i] = random(70, w - 70);
                by[i] = random(60, h - 60);
                bh[i] = random(360);
                bk[i] = 1;
              } else {
                continue;
              }
            }
            any = true;
            int k = bk[i];
            for (int s = 0; s < SP; s++) {
              if (k <= KMAX) dSpark(bx[i], by[i], s, SP, k, 2, dHue(bh[i] + k * 4));   // new sparks
              if (k > 4)     dSpark(bx[i], by[i], s, SP, k - 4, 2, TFT_BLACK);         // erase the tail
            }
            if (k >= KMAX + 4) bk[i] = 0;                // tail fully erased: slot is free
            else               bk[i]++;
          }
          if (!any && !dTimeLeft(3400)) break;           // nothing left and no new launches
          delay(8);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 22:  // Two rainbow worms on different looping paths at the same time (4.2 s)
      {
        Serial.println("22-HourDance: Rainbow worms");
        const int L = 120;                          // body length in steps
        int wx[2][L], wy[2][L];
        for (int k = 0; k < 2; k++)
          for (int i = 0; i < L; i++) {
            wx[k][i] = -1000;
            wy[k][i] = -1000;
          }
        float t  = 0;
        float ph = random(628) / 100.0f;
        int   n  = 0;
        dPhase();
        while (dTimeLeft(4200)) {
          for (int sub = 0; sub < 3; sub++) {
            t += 0.016f;
            for (int k = 0; k < 2; k++) {
              int x, y;
              if (k == 0) {                         // worm 1: 3 across, 2 down
                x = cx + (int)((cx - 26) * sinf(3.0f * t + ph));
                y = cy + (int)((cy - 26) * sinf(2.0f * t));
              } else {                              // worm 2: 2 across, 3 down (crosses worm 1)
                x = cx + (int)((cx - 26) * sinf(2.0f * t + ph + 1.57f));
                y = cy + (int)((cy - 26) * sinf(3.0f * t));
              }
              int idx = n % L;
              if (wx[k][idx] > -1000) tft.fillCircle(wx[k][idx], wy[k][idx], 11, TFT_BLACK);  // tail end
              wx[k][idx] = x;
              wy[k][idx] = y;
              tft.fillCircle(x, y, 11, dHue(n * 2 + off + k * 180));                          // head
            }
            n++;
          }
          delay(25);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 23:  // Lightning: many quick strokes, 1-3 bolts at once, no sky flash (about 4 s)
      {
        Serial.println("23-HourDance: Lightning storm");
        const int MAXPT = 24, NB = 3, FK = 6;
        int px[NB][MAXPT], py[NB][MAXPT], pn[NB];       // main bolts
        int fx[NB][FK], fy[NB][FK];                     // one fork per bolt
        const uint16_t GLOW   = tft.color565(150, 180, 255);
        const uint16_t AFTER  = tft.color565(40, 60, 140);    // dim afterglow of the bolt
        const uint16_t AFTERG = tft.color565(15, 25, 70);
        tft.fillScreen(TFT_BLACK);                      // dark sky; bolts are erased by redrawing in black
        dPhase();
        while (dTimeLeft(3600)) {                       // no new stroke after 3.6 s
          int nb = random(1, NB + 1);                   // 1 to 3 bolts at the same moment
          for (int b = 0; b < nb; b++) {
            int n = 1;
            px[b][0] = random(30, w - 30);
            py[b][0] = 0;
            while (py[b][n - 1] < h && n < MAXPT) {
              px[b][n] = constrain(px[b][n - 1] + random(-35, 36), 10, w - 10);
              py[b][n] = py[b][n - 1] + random(18, 34);
              n++;
            }
            pn[b] = n;
            int dir = random(2) ? 1 : -1;               // fork from the middle of the bolt
            fx[b][0] = px[b][n / 2];
            fy[b][0] = py[b][n / 2];
            for (int i = 1; i < FK; i++) {
              fx[b][i] = constrain(fx[b][i - 1] + dir * random(5, 25), 0, w - 1);
              fy[b][i] = fy[b][i - 1] + random(10, 22);
            }
          }
          for (int b = 0; b < nb; b++) {                // strike
            dBolt(px[b], py[b], pn[b], TFT_WHITE, GLOW);
            dBolt(fx[b], fy[b], FK, GLOW, GLOW);
          }
          delay(90);
          for (int b = 0; b < nb; b++) {                // fade to a dim afterglow
            dBolt(px[b], py[b], pn[b], AFTER, AFTERG);
            dBolt(fx[b], fy[b], FK, AFTERG, AFTERG);
          }
          delay(50);
          for (int b = 0; b < nb; b++) {                // erase
            dBolt(px[b], py[b], pn[b], TFT_BLACK, TFT_BLACK);
            dBolt(fx[b], fy[b], FK, TFT_BLACK, TFT_BLACK);
          }
          if (random(100) > 90) {
            tft.invertDisplay(false); delay(10);
            tft.invertDisplay(true);  delay(200);
          }
          delay(random(30, 140));                       // short gap, then the next stroke
        }
        break;
      }


    //------------------------------------------------------------------------
    case 24:  // Snowfall, with snow piling up along the bottom (4.2 s)
      {
        Serial.println("24-HourDance: Snowfall");
        const int NF = 90;
        int fx[NF], fy[NF], fv[NF];
        for (int i = 0; i < NF; i++) {
          fx[i] = random(w);
          fy[i] = random(-h, h);
          fv[i] = random(2, 6);                      // fall speed (bigger = closer)
        }
        const uint16_t FLAKE = tft.color565(220, 235, 255);
        dPhase();
        while (dTimeLeft(4200)) {
          int g = (int)(dEl() * 14UL / 4200UL);      // ground height grows to 14 px
          if (g > 0) tft.fillRect(0, h - g, w, g, TFT_WHITE);
          for (int i = 0; i < NF; i++) {
            int sz = fv[i] / 2;                      // 1..2 px radius
            if (fy[i] >= 0) tft.fillCircle(fx[i], fy[i], sz, TFT_BLACK);
            fy[i] += fv[i];
            fx[i] += random(-1, 2);                  // drift
            if (fy[i] > h - g - 3) {                 // landed: restart above the screen
              fy[i] = -random(0, 40);
              fx[i] = random(w);
            } else if (fy[i] >= 0) {
              tft.fillCircle(fx[i], fy[i], sz, FLAKE);
            }
          }
          delay(20);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 25:  // Kaleidoscope: every shape is mirrored into all four corners (4 s)
      {
        Serial.println("25-HourDance: Kaleidoscope");
        int n = 0;
        dPhase();
        while (dTimeLeft(4000)) {
          int x = random(8, cx), y = random(8, cy);
          int r = random(6, 26);
          uint16_t c = dHue(n * 7 + off);
          int kind = random(3);
          for (int m = 0; m < 4; m++) {
            int mx = (m & 1) ? (w - 1 - x) : x;
            int my = (m & 2) ? (h - 1 - y) : y;
            if (kind == 0)      tft.fillCircle(mx, my, r, c);
            else if (kind == 1) tft.fillRect(mx - r, my - r, 2 * r, 2 * r, c);
            else {
              tft.drawCircle(mx, my, r, c);
              tft.drawCircle(mx, my, r - 1, c);
              tft.drawCircle(mx, my, r - 2, c);
            }
          }
          n++;
          delay(20);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 26:  // Raindrops: ripples all the time, no pauses between groups (4.2 s)
      {
        Serial.println("26-HourDance: Raindrops");
        const int ND = 5;
        int dx[ND], dy[ND], dr[ND], dm[ND];
        for (int i = 0; i < ND; i++) {
          dx[i] = random(60, w - 60);
          dy[i] = random(50, h - 50);
          dr[i] = 7 * random(0, 14);                    // each drop starts at a different stage
          dm[i] = random(70, 111);                      // each drop's final radius
        }
        const uint16_t RC[3] = { tft.color565(210, 245, 255),    // bright
                                 tft.color565(60, 160, 255),     // mid
                                 tft.color565(20, 70, 160)
                               };    // dim
        dPhase();
        while (dTimeLeft(4200)) {
          for (int i = 0; i < ND; i++) {
            dr[i] += 7;
            if (dr[i] > dm[i]) {                        // finished: wipe its last 3 rings...
              for (int j = 1; j <= 3; j++) {
                int rr = dr[i] - j * 7;
                if (rr > 0) tft.drawCircle(dx[i], dy[i], rr, TFT_BLACK);
              }
              dx[i] = random(60, w - 60);               // ...and start a new drop right away
              dy[i] = random(50, h - 50);
              dr[i] = 0;
              dm[i] = random(70, 111);
            }
            for (int j = 0; j < 4; j++) {               // j = 3 erases the oldest ring
              int rr = dr[i] - j * 7;
              if (rr > 0) tft.drawCircle(dx[i], dy[i], rr, (j < 3) ? RC[j] : TFT_BLACK);
            }
          }
          delay(30);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 27:  // Spirographs: the same shape repeated around the display (about 3.5 s)
      {
        Serial.println("27-HourDance: Spirograph");
        const int COLS = 4, ROWS = 2, NC = COLS * ROWS;   // 8 copies; change these for more or fewer
        const float KS[3] = { 5.0f, 7.0f, 3.0f };         // whole numbers close the curve
        const float DS[3] = { 1.4f, 1.8f, 1.2f };
        int pick = random(3);
        float k  = KS[pick];
        float dd = DS[pick];
        const int cw = w / COLS, ch = h / ROWS;           // one cell per copy
        float sc = (min(cw, ch) / 2 - 5) / ((k - 1.0f) + dd);
        int ox[NC], oy[NC], lx[NC], ly[NC];               // cell centres and last pen positions
        for (int m = 0; m < NC; m++) {
          ox[m] = (m % COLS) * cw + cw / 2;
          oy[m] = (m / COLS) * ch + ch / 2;
          lx[m] = ox[m] + (int)(sc * ((k - 1.0f) + dd));
          ly[m] = oy[m];
        }
        const int NP = 900;
        dPhase();
        PACED(NP, 3000, i) {
          float t = (i + 1) * 6.2831853f / NP;
          float x = (k - 1.0f) * cosf(t) + dd * cosf((k - 1.0f) * t);
          float y = (k - 1.0f) * sinf(t) - dd * sinf((k - 1.0f) * t);
          for (int m = 0; m < NC; m++) {
            int nx = ox[m] + (int)(sc * x);
            int ny = oy[m] + (int)(sc * y);
            uint16_t c = dHue(i * 720 / NP + m * 45 + off);   // each copy has its own colour shift
            tft.drawLine(lx[m], ly[m], nx, ny, c);
            tft.drawLine(lx[m] + 1, ly[m], nx + 1, ny, c);    // slightly thicker pen
            lx[m] = nx;
            ly[m] = ny;
          }
        }
        dHold(500);
        break;
      }

    //    //------------------------------------------------------------------------
    //    case 28:  // Coloured blocks fall and stack up (4.2 s)
    //      {
    //        Serial.println("28-HourDance: Falling blocks");
    //        const int BS = w / 15;
    //        const int cols = min(w / BS, 40);
    //        const int rowsMax = h / BS - 1;
    //        int colH[40];
    //        for (int i = 0; i < 40; i++) colH[i] = 0;
    //        const int NFALL = 8;
    //        int bc[NFALL], by[NFALL], bv[NFALL], bh[NFALL];
    //        for (int i = 0; i < NFALL; i++) {            // every falling block gets its own column
    //          bool ok;
    //          do {
    //            bc[i] = random(cols);
    //            ok = true;
    //            for (int j = 0; j < i; j++) if (bc[j] == bc[i]) ok = false;
    //          } while (!ok);
    //          by[i] = -BS * random(0, 12);
    //          bv[i] = random(6, 14);
    //          bh[i] = random(360);
    //        }
    //        dPhase();
    //        while (dTimeLeft(4200)) {
    //          for (int i = 0; i < NFALL; i++) {
    //            int x = bc[i] * BS;
    //            if (by[i] > -BS) tft.fillRect(x, by[i], BS - 1, BS - 1, TFT_BLACK);   // erase old spot
    //            by[i] += bv[i];
    //            int floorY = h - (colH[bc[i]] + 1) * BS;
    //            if (by[i] >= floorY) {                   // landed
    //              by[i] = floorY;
    //              tft.fillRect(x, by[i], BS - 1, BS - 1, dHue(bh[i]));
    //              if (colH[bc[i]] < rowsMax) colH[bc[i]]++;
    //              bool ok;
    //              int c;
    //              do {                                   // new block in a free column
    //                c = random(cols);
    //                ok = true;
    //                for (int j = 0; j < NFALL; j++) if (j != i && bc[j] == c) ok = false;
    //              } while (!ok);
    //              bc[i] = c;
    //              by[i] = -BS;
    //              bv[i] = random(6, 14);
    //              bh[i] = random(360);
    //            } else if (by[i] > -BS) {
    //              tft.fillRect(x, by[i], BS - 1, BS - 1, dHue(bh[i]));
    //            }
    //          }
    //          delay(20);
    //        }
    //        break;
    //      }

    //    //------------------------------------------------------------------------
    //    case 28: // Coloured blocks fall and stack up (4.2 s)
    //      {
    //        Serial.println("28-HourDance: Falling blocks");
    //
    //        const int BS = w / 15;
    //        const int cols = min(w / BS, 40);
    //        const int rowsMax = h / BS - 1;
    //
    //        int colH[40];
    //        for (int i = 0; i < 40; i++) colH[i] = 0;
    //
    //        const int NFALL = 8;
    //
    //        int  bc[NFALL], by[NFALL], bv[NFALL], bh[NFALL];
    //        bool active[NFALL];
    //
    //        for (int i = 0; i < NFALL; i++) {
    //          bool ok;
    //          do {
    //            bc[i] = random(cols);
    //            ok = true;
    //            for (int j = 0; j < i; j++)
    //              if (bc[j] == bc[i]) ok = false;
    //          } while (!ok);
    //
    //          by[i] = -BS * random(0, 12);
    //          bv[i] = random(6, 14);
    //          bh[i] = random(360);
    //          active[i] = true;
    //        }
    //
    //        dPhase();
    //
    //        while (dTimeLeft(4200)) {
    //
    //          for (int i = 0; i < NFALL; i++) {
    //            if (!active[i]) continue;
    //            int x = bc[i] * BS;
    //            if (by[i] > -BS)
    //              tft.fillRect(x, by[i], BS - 1, BS - 1, TFT_BLACK);
    //            by[i] += bv[i];
    //
    //            int floorY = h - (colH[bc[i]] + 1) * BS;
    //            if (by[i] >= floorY) {     // landed
    //              by[i] = floorY;
    //              tft.fillRect(x, by[i], BS - 1, BS - 1, dHue(bh[i]));
    //              if (colH[bc[i]] < rowsMax)
    //                colH[bc[i]]++;
    //
    //              // Count columns that still have room
    //              int freeCols = 0;
    //              for (int c = 0; c < cols; c++) {
    //                if (colH[c] < rowsMax)
    //                  freeCols++;
    //              }
    //
    //              // No room left anywhere
    //              if (freeCols == 0) {
    //                active[i] = false;
    //                continue;
    //              }
    //
    //              bool ok;
    //              int c;
    //
    //              do {    // choose a free, non-full column
    //                c = random(cols);
    //                ok = (colH[c] < rowsMax);
    //                for (int j = 0; j < NFALL; j++) {
    //                  if (j != i && active[j] && bc[j] == c)
    //                    ok = false;
    //                }
    //              } while (!ok);
    //
    //              bc[i] = c;
    //              by[i] = -BS;
    //              bv[i] = random(6, 14);
    //              bh[i] = random(360);
    //            }
    //            else if (by[i] > -BS) {
    //              tft.fillRect(x, by[i], BS - 1, BS - 1, dHue(bh[i]));
    //            }
    //          }
    //          delay(20);
    //        }
    //        break;
    //      }
    //------------------------------------------------------------------------
    case 28: // Coloured blocks fall and stack up (4.2 s)
      {
        Serial.println("28-HourDance: Falling blocks");

        const int BS = w / 15;
        const int cols = min(w / BS, 40);
        const int rowsMax = h / BS;

        int colH[40];
        for (int i = 0; i < 40; i++)
          colH[i] = 0;

        const int NFALL = 8;

        int bc[NFALL], by[NFALL], bv[NFALL], bh[NFALL];
        bool active[NFALL];

        // Initial falling blocks
        for (int i = 0; i < NFALL; i++) {

          bool ok;

          do {
            bc[i] = random(cols);

            ok = true;

            for (int j = 0; j < i; j++)
              if (bc[j] == bc[i])
                ok = false;

          } while (!ok);

          by[i] = -BS * random(0, 12);
          bv[i] = random(6, 14);
          bh[i] = random(360);
          active[i] = true;
        }

        dPhase();

        while (dTimeLeft(4200)) {

          for (int i = 0; i < NFALL; i++) {

            if (!active[i])
              continue;

            int x = bc[i] * BS;

            // Erase old position
            if (by[i] > -BS)
              tft.fillRect(x, by[i], BS - 1, BS - 1, TFT_BLACK);

            by[i] += bv[i];

            int floorY = h - (colH[bc[i]] + 1) * BS;

            if (by[i] >= floorY) {     // Landed

              by[i] = floorY;

              tft.fillRect(x, by[i], BS - 1, BS - 1, dHue(bh[i]));

              if (colH[bc[i]] < rowsMax)
                colH[bc[i]]++;

              // ----------------------------------------------------
              // Build list of all legal destination columns.
              // A legal column:
              //   1. Is not full.
              //   2. Does not already have an active falling block.
              // ----------------------------------------------------

              int choices[40];
              int nChoices = 0;

              for (int c = 0; c < cols; c++) {

                if (colH[c] >= rowsMax)
                  continue;           // Column is full

                bool occupied = false;

                for (int j = 0; j < NFALL; j++) {

                  if (j != i &&
                      active[j] &&
                      bc[j] == c) {

                    occupied = true;
                    break;
                  }
                }

                if (!occupied)
                  choices[nChoices++] = c;
              }

              // No columns available, retire this falling block

              if (nChoices == 0) {
                active[i] = false;
                continue;
              }

              // Pick one of the legal columns

              bc[i] = choices[random(nChoices)];
              by[i] = -BS;
              bv[i] = random(6, 14);
              bh[i] = random(360);
            }
            else if (by[i] > -BS) {

              tft.fillRect(x, by[i], BS - 1, BS - 1,
                           dHue(bh[i]));
            }
          }

          delay(20);
        }

        break;
      }

    //------------------------------------------------------------------------
    case 29:  // Northern-lights curtains ripple across the sky (4.2 s)
      {
        Serial.println("29-HourDance: Aurora");
        const int CWID = 4, SEG = 6;
        const int nc = min(w / CWID, 128);
        int oT[128], oE[128];                           // top and end of each column's last curtain
        for (int c = 0; c < 128; c++) {
          oT[c] = 0;
          oE[c] = 0;
        }
        tft.fillScreen(TFT_BLACK);                      // cleared ONCE; after that only changes are repainted
        dPhase();
        while (dTimeLeft(4200)) {
          float t = dEl() * 0.0015f;
          for (int c = 0; c < nc; c++) {
            int x = c * CWID;
            float s = sinf(c * 0.045f + t) + 0.6f * sinf(c * 0.11f - t * 1.7f)
                      + 0.4f * sinf(c * 0.021f + t * 0.6f);
            int top = cy - 40 + (int)(s * 45);
            int len = 96 + (int)(36 * sinf(c * 0.07f + t * 1.1f));
            int sh  = len / SEG;
            int end = top + sh * SEG;
            float m = 0.5f + 0.5f * sinf(c * 0.03f - t);   // 0 = green, 1 = violet
            // Black out only what the old curtain covered and the new one does not
            if (top > oT[c]) tft.fillRect(x, oT[c], CWID, min(top, oE[c]) - oT[c], TFT_BLACK);
            if (end < oE[c]) tft.fillRect(x, max(end, oT[c]), CWID, oE[c] - max(end, oT[c]), TFT_BLACK);
            for (int j = 0; j < SEG; j++) {
              float v = (j + 1) / (float)SEG;
              v = v * v;                             // dim at the top, bright at the lower edge
              tft.fillRect(x, top + j * sh, CWID, sh,
                           tft.color565((int)(v * m * 170),
                                        (int)(v * 255 * (1.0f - 0.4f * m)),
                                        (int)(v * (90 + 150 * m))));
            }
            oT[c] = top;
            oE[c] = end;
          }
        }
        break;
      }

    //------------------------------------------------------------------------
    case 30:  // Warp speed: stars are born right at the centre and streak outward (4.2 s)
      {
        Serial.println("30-HourDance: Warp speed");
        const int NS = 180;
        // sr is the distance from center to start the lines.
        float sa[NS], sr[NS];
        int hx[NS], hy[NS], tx[NS], ty[NS];
        for (int i = 0; i < NS; i++) {
          sa[i] = random(628) / 100.0f;
          sr[i] = random(1, 30);          // field starts populated, mostly near the centre
          hx[i] = tx[i] = cx + (int)(cosf(sa[i]) * sr[i]);
          hy[i] = ty[i] = cy + (int)(sinf(sa[i]) * sr[i]);
        }
        dPhase();
        while (dTimeLeft(4200)) {
          for (int i = 0; i < NS; i++) {
            /* Testing */
            // tft.fillCircle(hx[i], hy[i], 1, TFT_RED);
            /* End Testing */
            tft.drawLine(tx[i], ty[i], hx[i], hy[i], TFT_BLACK);   // erase old streak
            tx[i] = hx[i];
            ty[i] = hy[i];
            sr[i] = sr[i] * 1.07f + 0.6f;                           // accelerate outward
            hx[i] = cx + (int)(cosf(sa[i]) * sr[i]);
            hy[i] = cy + (int)(sinf(sa[i]) * sr[i]);
            if (hx[i] < 0 || hx[i] >= w || hy[i] < 0 || hy[i] >= h) {   // off screen: new star at the centre
              sa[i] = random(628) / 100.0f;
              sr[i] = random(0, 3);
              hx[i] = tx[i] = cx + (int)(cosf(sa[i]) * sr[i]);
              hy[i] = ty[i] = cy + (int)(sinf(sa[i]) * sr[i]);
              continue;
            }
            int v = min(255, 150 + (int)(sr[i] * 0.8f));            // bright from the start
            uint16_t c = tft.color565(v, v, 255);
            tft.drawLine(tx[i], ty[i], hx[i], hy[i], c);
            if (sr[i] > 120) tft.drawLine(tx[i] + 1, ty[i], hx[i] + 1, hy[i], c);
          }
          delay(12);
        }
        break;
      }
    //------------------------------------------------------------------------
    case 31:  // Rainbow DNA double helix scrolling across the screen (3.8 s)
      {
        Serial.println("31-HourDance: DNA helix");
        const int SPX = 8;
        const int nx = min(w / SPX, 64);
        int ya[64], yb[64];
        for (int i = 0; i < 64; i++) {
          ya[i] = -1000;
          yb[i] = -1000;
        }
        const uint16_t RUNG = tft.color565(70, 70, 70);
        dPhase();
        while (dTimeLeft(3800)) {
          float t = dEl() * 0.003f;
          for (int i = 0; i < nx; i++) {
            int x = SPX / 2 + i * SPX;
            if (ya[i] > -1000) {           // erase this column's old rung and beads
              tft.drawLine(x, ya[i], x, yb[i], TFT_BLACK);
              tft.fillCircle(x, ya[i], 3, TFT_BLACK);
              tft.fillCircle(x, yb[i], 3, TFT_BLACK);
            }
            float a = i * 0.22f + t;
            int amp = (tft.height() / 2) - 10;
            // ya[i] = cy + (int)(100 * sinf(a));
            // yb[i] = cy - (int)(100 * sinf(a));       // opposite strand
            ya[i] = cy + (int)(amp * sinf(a));
            yb[i] = cy - (int)(amp * sinf(a));
            tft.drawLine(x, ya[i], x, yb[i], RUNG);
            tft.fillCircle(x, ya[i], 3, dHue(i * 6 + off));
            tft.fillCircle(x, yb[i], 3, dHue(i * 6 + off + 180));
          }
          delay(10);
        }
        break;
      }
    default: HourDance(0);  // Just in case...  Just in case!
  }
  tft.setTextDatum(prevDatum);   // Whatever it was!
  tft.fillScreen(TFT_BLACK);     // Hide the bodies!  I was never here!!
}
/*******************************************************************************************/
bool jpg_output_Sprite(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap)
/*******************************************************************************************/
{
  if (!targetSprite) return 0; // safety check

  // Stop further decoding if image runs off bottom of sprite
  if (y >= targetSprite->height()) return 0;

  // Push block into whichever sprite is currently active
  targetSprite->pushImage(x, y, w, h, bitmap);

  return 1; // continue decoding
}
/*******************************************************************************************/
void debugTime()
/*******************************************************************************************/
{
  Serial.printf("%02i:%02i:%02i - ", iHour, iMin, iSec);
}
/*******************************************************************************************/
bool GetMoonData()
/*******************************************************************************************/
{
  return (parseMoonData(apiKey, latitude, longitude) == 200);
}
/*******************************************************************************************/
// Given:   latitude (phi), altitude (h), azimuth (A)
// Returns: declination (delta)
float moonDeclination(float latitude, float altitude, float azimuth)
/*******************************************************************************************/
{
  static float phi;
  static float h;
  static float A;

  // Convert everything to radians
  phi = radians(latitude);
  h   = radians(altitude);
  A   = radians(azimuth);

  // Formula: sin δ = sin φ * sin h + cos φ * cos h * cos A
  return degrees(asin(sin(phi) * sin(h) + cos(phi) * cos(h) * cos(A)));
}
/*******************************************************************************************/
// From CoP Nov 15
float maxMoonAltitude(float latitude, float fDeclination)
/*******************************************************************************************/
{
  return 90.0 - fabs(latitude - fDeclination);
}
/*******************************************************************************************/
float minMoonAltitude(float latitude, float declination)
/*******************************************************************************************/
{
  return -(90.0f - fabs(latitude + declination));
}
/*******************************************************************************************/
float ComputeArrow(float altitude)
/*******************************************************************************************/
{
  static float prevAlt = 0.0f;
  static bool wasRising = true;
  static MoonQuadrant quad = RISE_TO_MAX;
  bool rising;
  float pct, rot;

  rising = (altitude > prevAlt);

  // Detect direction changes
  if (wasRising && !rising) quad = MAX_TO_SET;
  if (!wasRising && rising) quad = MIN_TO_RISE;

  // Detect horizon crossings
  if (prevAlt >= 0.0f && altitude < 0.0f) quad = SET_TO_MIN;
  if (prevAlt <= 0.0f && altitude > 0.0f) quad = RISE_TO_MAX;

  switch (quad)
  {
    case RISE_TO_MAX:  // 0
      pct = constrain(altitude / fMaxAltitude, 0.0f, 1.0f);
      rot = 90.0f * (1.0f - pct);
      break;

    case MAX_TO_SET:  // 1
      pct = constrain(altitude / fMaxAltitude, 0.0f, 1.0f);
      rot = 270.0f + 90.0f * pct;
      if (rot >= 360.0f)
        rot -= 360.0f;
      break;

    case SET_TO_MIN:  // 2
      pct = constrain(fabs(altitude) / fabs(fMinAltitude), 0.0f, 1.0f);
      rot = 270.0f - 90.0f * pct;
      break;

    case MIN_TO_RISE: // 3
      pct = constrain(
              fabs(altitude) / fabs(fMinAltitude), 0.0f, 1.0f);
      rot = 90.0f + 90.0f * pct;
      break;

    default: rot = 0.0f; break;
  }
  prevAlt = altitude;
  wasRising = rising;

  return rot;
}
/*******************************************************************************************/
bool MoonMaxHeightTime( const char *riseStr, const char *setStr,
                        char *outStr, size_t outSize)
/*******************************************************************************************/
{
  static int riseH, riseM, setH, setM, riseMin, setMin, culmination;

  if (sscanf(riseStr, "%d:%d", &riseH, &riseM) != 2) return false;
  if (sscanf(setStr, "%d:%d", &setH, &setM) != 2)    return false;

  riseMin = riseH * 60 + riseM;
  setMin  = setH * 60 + setM;

  if (strlen(riseStr) < 5 || strlen(setStr) < 5) return false;  // If no rise today.

  if (setMin < riseMin) setMin += 1440;  // If set occurs after midnight, fix it.

  culmination = (riseMin + setMin) / 2;
  culmination %= 1440;

  snprintf(outStr, outSize, "%02d:%02d", culmination / 60, culmination % 60);

  return true;
}
/*******************************************************************************************/
double rad_to_degrees(double radians)
/*******************************************************************************************/
{
  return radians * (180.0 / M_PI);
}
/*******************************************************************************************/
const char* DegreesToCompass16(float degrees)
/*******************************************************************************************/
{
  static const char* dir[16] =
  {
    "N", "NNE", "NE", "ENE",
    "E", "ESE", "SE", "SSE",
    "S", "SSW", "SW", "WSW",
    "W", "WNW", "NW", "NNW"
  };

  // Normalize to 0-359.999
  while (degrees < 0)    degrees += 360.0f;
  while (degrees >= 360) degrees -= 360.0f;

  // Add half a sector (11.25°) for rounding
  iCompassIndex = (int)((degrees + 11.25f) / 22.5f) % 16;

  return dir[iCompassIndex];
}
/*******************************************************************************************/
const char* DegreesToCompass8(float degrees)
/*******************************************************************************************/
{
  static const char* dir[8] =
  {
    "N", "NE", "E", "SE",
    "S", "SW", "W", "NW"
  };

  // Normalize to 0-359.999
  while (degrees < 0.0f)
    degrees += 360.0f;

  while (degrees >= 360.0f)
    degrees -= 360.0f;

  // Add half a sector (22.5°) for rounding
  iCompassIndex = (int)((degrees + 22.5f) / 45.0f) % 8;

  return dir[iCompassIndex];
}
/*******************************************************************************************/
int parseMoonData(char* _KEY, float _LAT, float _LON)
/*******************************************************************************************/
{
  int error_code = 0;  // Claude fix

  sprintf(moonURL, "https://api.ipgeolocation.io/v3/astronomy?apiKey=%s&lat=%f&long=%f",
          _KEY, _LAT, _LON);

  //  Serial.println("Calling URL: ");
  //  Serial.println(moonURL);
  startMillis = millis();
  HTTPClient http;
  http.begin(moonURL);
  int httpCode = http.GET();
  if (httpCode > 399)
  {
    http.end();
    return httpCode;
  }

  String payload = http.getString();
  //  Serial.println("api.ipgeolocation.io/v3/astronomy Return Packet");
  //  Serial.println(payload);

  // String input;

  JsonDocument doc;

  DeserializationError error = deserializeJson(doc, payload);

  if (error) {
    Serial.print("deserializeJson() failed: ");
    Serial.println(error.c_str());
    return (-1);
  }

  // First, the character variables

  JsonObject location = doc["location"];

  const char* location_latitudeL  = location["latitude"]  | "";  // "18.19121"
  const char* location_longitudeL = location["longitude"] | "";  // "120.55044"

  JsonObject astronomy = doc["astronomy"];

  // Small change for astronomy v3 to look inside ["astronomy"] for date and time.
  // Change per "https://arduinojson.org/v7/assistant" is to change to using "const char*"
  // The following is in ISO8601 format that Excel loves.
  const char * current_dateL = astronomy["date"] | "";          // "2025-06-30"
  const char * current_timeL = astronomy["current_time"] | "";  // "16:05:59.374"
  const char * sunriseL      = astronomy["sunrise"] | "";       // "05:25"
  const char * sunsetL       = astronomy["sunset"] | "";        // "18:37"
  const char * sun_statusL   = astronomy["sun_status"] | "";    // "-"
  const char * solar_noonL   = astronomy["solar_noon"] | "";    // "12:01"
  const char * day_lengthL   = astronomy["day_length"] | "";    // "13:12"
  const char * moonriseL     = astronomy["moonrise"] | "";      // "09:50"
  const char * moonsetL      = astronomy["moonset"] | "";       // "22:33"
  const char * moon_statusL  = astronomy["moon_status"] | "";   // "-"
  const char * moon_phaseL   = astronomy["moon_phase"] | "";    // "WAXING_CRESCENT"
  const char * moon_illum_pctT = astronomy["moon_illumination_percentage"] | ""; // "26.53"

  // Do the copy outs
  strlcpy(location_longitude, location_longitudeL, sizeof(location_longitude));
  strlcpy(location_latitude, location_latitudeL, sizeof(location_latitude));
  strlcpy(current_time, current_timeL, sizeof(current_time));
  strlcpy(current_date, current_dateL, sizeof(current_date));
  strlcpy(sunrise, sunriseL, sizeof(sunrise));
  strlcpy(sunset, sunsetL, sizeof(sunset));
  strlcpy(sun_status, sun_statusL, sizeof(sun_status));
  strlcpy(solar_noon, solar_noonL, sizeof(solar_noon));
  strlcpy(day_length, day_lengthL, sizeof(day_length));
  strlcpy(moonrise, moonriseL, sizeof(moonrise));
  strlcpy(moonset, moonsetL, sizeof(moonset));
  strlcpy(moon_status, moon_statusL, sizeof(moon_status));
  strlcpy(moon_phase, moon_phaseL, sizeof(moon_phase));
  strlcpy(moon_illum_pct, moon_illum_pctT, sizeof(moon_illum_pct));

  // Then the numeric variables
  sun_altitude  = astronomy["sun_altitude"];   // 33.009196129845215
  sun_azimuth   = astronomy["sun_azimuth"];    // 286.2520179561225
  sun_distance  = astronomy["sun_distance"];   // 152082740.2434402
  moon_altitude = astronomy["moon_altitude"];  // 79.98075904963498
  moon_distance = astronomy["moon_distance"];  // 391324.0794163109
  moon_azimuth  = astronomy["moon_azimuth"];   // 168.85244425102178
  moon_parallactic_angle = astronomy["moon_parallactic_angle"];  // -10.690759049458498

  http.end();
  return httpCode;
}
/*****************************************************************************/
/*
   Call it thus:
   safeLoadOFR_Font("EldoradoRomanTTF", EldoradoRomanTTF,
                sizeof(EldoradoRomanTTF), __LINE__, __func__);
*/
// Loads a TrueType font into OpenFontRender, but ONLY if it is not already
// the loaded font - so it is cheap to call every frame.
//   fontName - any label; used to recognise "same font as last time"
//   __LINE__ / __func__ - where it was called from, for error messages
// Returns true on success.
bool safeLoadOFR_Font(const char* fontName, const uint8_t* fontData,
                      size_t size, int line, const char* funcName)
/*****************************************************************************/
{
  static const char* lastFontName = nullptr;  // remember last loaded font

  // If the same font is requested again, skip reload
  if (lastFontName && strcmp(lastFontName, fontName) == 0) {
    // Optional: log that we skipped
    //    time(&UTC); workTime_t = UTC + iHomeOffset;
    //    tm = localtime(&workTime_t);
    // Serial.printf("%02i:%02i:%02i Font '%s' already loaded, "
    //               "skipping reload (called from %s: %d)\r\n",
    //               tm->tm_hour, tm->tm_min, tm->tm_sec,
    //               fontName, funcName, line);
    return true;
  }

  // REVIEW: unloadFont() does not throw C++ exceptions, so try/catch does
  //         nothing here.  A plain ofr.unloadFont(); is enough.
  int rc = 0;  // try {
  ofr.unloadFont();
  //  } catch (...) {
  //    Serial.println("unloadFont failed, continuing anyway...");
  //  }

  rc = ofr.loadFont(fontData, size);   // 0 = OK, anything else = error
  if (rc) {
    printFontError(fontName, rc, funcName, line);
    return false;
  }

  // Update the last loaded font name
  lastFontName = fontName;
  return true;
}
/*****************************************************************************/
void printFontError(const char* fontName, int rc, const char* func, int line)
/*****************************************************************************/
// Prints a readable font-load error on the serial monitor.
{
  Serial.printf("Render loadFont error for %s\r\n", fontName);
  // REVIEW: "line - 2" is odd - __LINE__ is already the line of the call.
  Serial.printf("In routine %s, near line %d\r\n", func, line - 2);
  Serial.printf("Error code %i\r\n", rc);
  // Optional: map known error codes to text
  // REVIEW: OpenFontRender returns FreeType error codes, where
  //         1 = cannot open resource, 2 = unknown file format,
  //         3 = invalid file format.  The texts below are guesses and do
  //         not match.  Printing the number is the reliable part.
  switch (rc) {
    case 1: Serial.println("Error: Cannot open font file."); break;
    case 2: Serial.println("Error: Unknown font file format."); break;
    case 3: Serial.println("Error: Invalid font file format."); break;
    // Add more codes as you discover them
    default: Serial.println("Error: Unknown font file code."); break;
  }
}
