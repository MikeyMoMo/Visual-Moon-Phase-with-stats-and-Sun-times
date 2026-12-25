#include <math.h>
#include <time.h>

static inline double sinD(double d) {
  return sin(d * DEG_TO_RAD);
}
static inline double cosD(double d) {
  return cos(d * DEG_TO_RAD);
}

static bool eclipseCore(double k, bool solar, EclipseCore &c) {
  double T = k / 1236.85, T2 = T * T, T3 = T2 * T, T4 = T3 * T;

  double F = 160.7108 + 390.67050284 * k - 0.0016118 * T2 - 0.00000227 * T3 + 0.000000011 * T4;
  if (fabs(sinD(F)) > 0.36) return false;           // Moon too far from a node

  double JDE = 2451550.09766 + 29.530588861 * k + 0.00015437 * T2 - 0.000000150 * T3 + 0.00000000073 * T4;
  double E  = 1 - 0.002516 * T - 0.0000074 * T2;
  double M  = 2.5534 + 29.10535670 * k - 0.0000014 * T2 - 0.00000011 * T3;
  double Mp = 201.5643 + 385.81693528 * k + 0.0107582 * T2 + 0.00001238 * T3 - 0.000000058 * T4;
  double Om = 124.7746 - 1.56375588 * k + 0.0020672 * T2 + 0.00000215 * T3;
  double A1 = 299.77 + 0.107408 * k - 0.009173 * T2;

  // Only the first two coefficients differ between solar and lunar
  double cMp = solar ? -0.4075 : -0.4065;
  double cM  = solar ?  0.1721 :  0.1727;

  JDE += cMp * sinD(Mp) + cM * E * sinD(M)
         + 0.0161 * sinD(2 * Mp) - 0.0097 * sinD(2 * F)
         + 0.0073 * E * sinD(Mp - M) - 0.0050 * E * sinD(Mp + M)
         - 0.0023 * sinD(Mp - 2 * F) + 0.0021 * E * sinD(2 * M)
         + 0.0012 * sinD(Mp + 2 * F) + 0.0006 * E * sinD(2 * Mp + M)
         - 0.0004 * sinD(3 * Mp) - 0.0003 * E * sinD(M + 2 * F)
         + 0.0003 * sinD(A1) - 0.0002 * E * sinD(M - 2 * F)
         - 0.0002 * E * sinD(2 * Mp - M) - 0.0002 * sinD(Om);

  double P = 0.2070 * E * sinD(M) + 0.0024 * E * sinD(2 * M) - 0.0392 * sinD(Mp)
             + 0.0116 * sinD(2 * Mp) - 0.0073 * E * sinD(Mp + M)
             + 0.0067 * E * sinD(Mp - M) + 0.0118 * sinD(2 * F);
  double Q = 5.2207 - 0.0048 * E * cosD(M) + 0.0020 * E * cosD(2 * M)
             - 0.3299 * cosD(Mp) - 0.0060 * E * cosD(Mp + M) + 0.0041 * E * cosD(Mp - M);
  double W = fabs(cosD(F));

  c.jde   = JDE;
  c.gamma = (P * cosD(F) + Q * sinD(F)) * (1 - 0.0048 * W);
  c.u     = 0.0059 + 0.0046 * E * cosD(M) - 0.0182 * cosD(Mp)
            + 0.0004 * cosD(2 * Mp) - 0.0005 * cosD(M + Mp);
  return true;
}

static const double DELTA_T = 69.0;  // TT-UTC seconds, approx. for 2026-2027
static time_t jdeToUnix(double jde) {
  return (time_t)llround((jde - 2440587.5) * 86400.0 - DELTA_T);
}

// ---------- Lunar ----------
//struct LunarEclipse {
//  time_t when;
//  const char* type;      // "Total", "Partial", "Penumbral"
//  double umbralMag, penumbralMag;
//};

static bool lunarEclipseForK(double k, LunarEclipse &out) {
  EclipseCore c;
  if (!eclipseCore(k, false, c)) return false;
  double ag = fabs(c.gamma);
  double penMag = (1.5573 + c.u - ag) / 0.5450;
  double umbMag = (1.0128 - c.u - ag) / 0.5450;
  if (penMag <= 0) return false;
  out.when = jdeToUnix(c.jde);
  out.umbralMag = umbMag;
  out.penumbralMag = penMag;
  out.type = (umbMag >= 1.0) ? "Total" : (umbMag > 0 ? "Partial" : "Penumbral");
  return true;
}

// Set minUmbralMag = 0 to skip penumbral-only eclipses.
bool nextLunarEclipse(time_t now, LunarEclipse &out, bool includePenumbral) {
  double jd = now / 86400.0 + 2440587.5;
  int n0 = (int)floor((jd - 2451550.09766) / 29.530588861) - 1;
  for (int n = n0; n < n0 + 80; n++) {
    LunarEclipse e;
    if (lunarEclipseForK(n + 0.5, e) && e.when > now && (includePenumbral || e.umbralMag > 0)) {
      out = e;
      return true;
    }
  }
  return false;
}

// ---------- Solar ----------
//struct SolarEclipse {
//  time_t when;
//  const char* type;      // "Total", "Annular", "Hybrid", "Partial" (+ "(non-central)")
//  double gamma;          // axis distance from Earth's centre; |gamma| < ~0.997 means central
//  double partialMag;     // only meaningful for "Partial", else 0
//};

static bool solarEclipseForK(double k, SolarEclipse &out) {
  EclipseCore c;
  if (!eclipseCore(k, true, c)) return false;
  double g = c.gamma, ag = fabs(g), u = c.u;
  if (ag > 1.5433 + u) return false;                // shadow misses Earth

  out.when = jdeToUnix(c.jde);
  out.gamma = g;
  out.u = u;
  out.partialMag = 0;
  if (ag < 0.9972) {                                // central eclipse
    if (u < 0) out.type = "Total";
    else if (u > 0.0047) out.type = "Annular";
    else out.type = (u < 0.00464 * sqrt(1 - g * g)) ? "Hybrid" : "Annular";
  } else if (ag < 0.9972 + fabs(u)) {               // axis grazes the limb
    out.type = (u < 0) ? "Total (non-central)" : "Annular (non-central)";
  } else {
    out.type = "Partial";
    out.partialMag = (1.5433 + u - ag) / (0.5461 + 2 * u);
  }
  return true;
}

bool nextSolarEclipse(time_t now, SolarEclipse &out) {
  double jd = now / 86400.0 + 2440587.5;
  int n0 = (int)floor((jd - 2451550.09766) / 29.530588861) - 1;
  for (int n = n0; n < n0 + 60; n++) {
    SolarEclipse e;
    if (solarEclipseForK((double)n, e) && e.when > now) {
      out = e;
      return true;
    }
  }
  return false;
}

// ---------- Moon altitude (low precision, ~0.3 deg) ----------
// lonDeg: east positive.  Returns apparent altitude in degrees (parallax + refraction included).
double moonAltitudeDeg(time_t t, double latDeg, double lonDeg) {
  double jd = t / 86400.0 + 2440587.5;
  double T  = (jd - 2451545.0) / 36525.0;

  double lam = 218.32 + 481267.881 * T
               + 6.29 * sinD(135.0 + 477198.87 * T) - 1.27 * sinD(259.3 - 413335.36 * T)
               + 0.66 * sinD(235.7 + 890534.22 * T) + 0.21 * sinD(269.9 + 954397.74 * T)
               - 0.19 * sinD(357.5 + 35999.05 * T)  - 0.11 * sinD(186.5 + 966404.03 * T);
  double bet = 5.13 * sinD(93.3 + 483202.02 * T) + 0.28 * sinD(228.2 + 960400.89 * T)
               - 0.28 * sinD(318.3 + 6003.15 * T)  - 0.17 * sinD(217.6 - 407332.21 * T);
  double par = 0.9508 + 0.0518 * cosD(135.0 + 477198.87 * T) + 0.0095 * cosD(259.3 - 413335.36 * T)
               + 0.0078 * cosD(235.7 + 890534.22 * T) + 0.0028 * cosD(269.9 + 954397.74 * T);

  double l = cosD(bet) * cosD(lam);
  double m = 0.9175 * cosD(bet) * sinD(lam) - 0.3978 * sinD(bet);
  double n = 0.3978 * cosD(bet) * sinD(lam) + 0.9175 * sinD(bet);
  double ra  = atan2(m, l) * RAD_TO_DEG;
  double dec = asin(n) * RAD_TO_DEG;

  double gmst = fmod(280.46061837 + 360.98564736629 * (jd - 2451545.0), 360.0);
  double ha   = gmst + lonDeg - ra;

  double sinAlt = sinD(latDeg) * sinD(dec) + cosD(latDeg) * cosD(dec) * cosD(ha);
  double alt = asin(sinAlt) * RAD_TO_DEG;
  alt -= par * cosD(alt);        // geocentric -> topocentric
  alt += 0.57;                   // rough refraction at the horizon
  return alt;
}

//enum Visibility { NOT_VISIBLE, PARTLY_VISIBLE, VISIBLE };

// Samples the Moon every 30 min from -90 to +90 min around greatest eclipse.
//Visibility lunarEclipseVisibility(const LunarEclipse &e, double latDeg, double lonDeg) {
//  int up = 0;
//  for (int i = -3; i <= 3; i++)
//    if (moonAltitudeDeg(e.when + i * 1800, latDeg, -lonDeg) > 0) up++;
//  return up == 7 ? ECL_VISIBLE : (up == 0 ? ECL_NOT_VISIBLE : ECL_PARTLY_VISIBLE);
//}

Visibility lunarEclipseVisibility(const LunarEclipse &e, double latDeg, double lonDeg) {
  int up = 0;
  for (int i = -3; i <= 3; i++) {
    double alt = moonAltitudeDeg(e.when + (time_t)i * 1800, latDeg, lonDeg);
    if (alt > 0.0) up++;
  }
  if (up == 0) return ECL_NOT_VISIBLE;
  if (up == 7) return ECL_VISIBLE;
  return ECL_PARTLY_VISIBLE;
}

typedef void (*LunarSkipCb)(const LunarEclipse&, Visibility);

// Keeps searching until it finds a lunar eclipse with the Moon fully or partly up.
// onSkip (optional) is called for each eclipse passed over on the way.
bool nextVisibleLunarEclipse(time_t now, double lat, double lon,
                             LunarEclipse &out, Visibility &vis,
                             LunarSkipCb onSkip = nullptr,
                             bool includePenumbral = true) {
  time_t t = now;
  for (int guard = 0; guard < 40; guard++) {      // 40 eclipses is roughly 20 years
    LunarEclipse e;
    if (!nextLunarEclipse(t, e, includePenumbral)) return false;
    Visibility v = lunarEclipseVisibility(e, lat, lon);
    if (v != ECL_NOT_VISIBLE) {
      out = e;
      vis = v;
      return true;
    }
    if (onSkip) onSkip(e, v);
    t = e.when + 86400;                           // resume after this one
  }
  return false;
}

// ---------- Local solar eclipse visibility ----------
static inline double dot3(const double a[3], const double b[3]) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

// Low-precision Sun direction (equatorial unit vector), ~0.01 deg
static void sunVec(double jd, double v[3]) {
  double n = jd - 2451545.0;
  double L = 280.460 + 0.9856474 * n;
  double g = 357.528 + 0.9856003 * n;
  double lam = L + 1.915 * sinD(g) + 0.020 * sinD(2 * g);
  v[0] = cosD(lam);
  v[1] = 0.9175 * sinD(lam);
  v[2] = 0.3978 * sinD(lam);
}

// Same Moon series as moonAltitudeDeg(): equatorial unit vector + horizontal parallax
static void moonVec(double jd, double v[3], double &par) {
  double T  = (jd - 2451545.0) / 36525.0;
  double lam = 218.32 + 481267.881 * T
               + 6.29 * sinD(135.0 + 477198.87 * T) - 1.27 * sinD(259.3 - 413335.36 * T)
               + 0.66 * sinD(235.7 + 890534.22 * T) + 0.21 * sinD(269.9 + 954397.74 * T)
               - 0.19 * sinD(357.5 + 35999.05 * T)  - 0.11 * sinD(186.5 + 966404.03 * T);
  double bet = 5.13 * sinD(93.3 + 483202.02 * T) + 0.28 * sinD(228.2 + 960400.89 * T)
               - 0.28 * sinD(318.3 + 6003.15 * T)  - 0.17 * sinD(217.6 - 407332.21 * T);
  par = 0.9508 + 0.0518 * cosD(135.0 + 477198.87 * T) + 0.0095 * cosD(259.3 - 413335.36 * T)
        + 0.0078 * cosD(235.7 + 890534.22 * T) + 0.0028 * cosD(269.9 + 954397.74 * T);
  v[0] = cosD(bet) * cosD(lam);
  v[1] = 0.9175 * cosD(bet) * sinD(lam) - 0.3978 * sinD(bet);
  v[2] = 0.3978 * cosD(bet) * sinD(lam) + 0.9175 * sinD(bet);
}

// Fundamental-plane axes: x = east, y = north, z = toward the Sun
static void fpBasis(const double s[3], double xh[3], double yh[3]) {
  double c = sqrt(s[0] * s[0] + s[1] * s[1]);
  xh[0] = -s[1] / c;        xh[1] = s[0] / c;         xh[2] = 0;
  yh[0] = -s[2] * s[0] / c; yh[1] = -s[2] * s[1] / c; yh[2] = c;
}

// Where the Moon's shadow axis crosses the fundamental plane (Earth radii)
static void axisXY(double jd, double &x, double &y) {
  double s[3], xh[3], yh[3], m[3], par;
  sunVec(jd, s);  fpBasis(s, xh, yh);
  moonVec(jd, m, par);
  double R = 1.0 / sinD(par);                      // Moon distance in Earth radii
  x = R * dot3(m, xh);
  y = R * dot3(m, yh);
}

static void observerVec(double jd, double latDeg, double lonDeg, double o[3]) {
  double u  = atan(0.99664719 * tan(latDeg * DEG_TO_RAD));
  double rs = 0.99664719 * sin(u), rc = cos(u);    // WGS84 flattening, sea level
  double th = (fmod(280.46061837 + 360.98564736629 * (jd - 2451545.0), 360.0) + lonDeg) * DEG_TO_RAD;
  o[0] = rc * cos(th);  o[1] = rc * sin(th);  o[2] = rs;
}

static LocalPt solarLocalPoint(time_t t, double offX, double offY, double u,
                               double lat, double lon) {
  double jd = t / 86400.0 + 2440587.5;
  double ax, ay;  axisXY(jd, ax, ay);
  ax += offX;  ay += offY;
  double s[3], xh[3], yh[3], o[3];
  sunVec(jd, s);  fpBasis(s, xh, yh);
  observerVec(jd, lat, lon, o);
  double xi = dot3(o, xh), eta = dot3(o, yh), zeta = dot3(o, s);
  LocalPt p;
  p.m      = sqrt((ax - xi) * (ax - xi) + (ay - eta) * (ay - eta));
  p.L1     = 0.5461 + u - 0.00466 * zeta;          // penumbra radius at your position
  p.L2     = u - 0.00464 * zeta;                   // umbra radius (negative = total)
  p.sinAlt = zeta / sqrt(dot3(o, o));              // Sun above horizon if > 0
  return p;
}

LocalSolar solarEclipseLocal(const SolarEclipse &e, double lat, double lon) {
  LocalSolar r = { false, 0, 0, "None", 0 };
  double jd0 = e.when / 86400.0 + 2440587.5;

  // Shadow velocity from the Moon model, then pin the axis to Meeus's gamma at greatest eclipse
  double xa, ya, xb, yb, xm, ym;
  axisXY(jd0 - 600.0 / 86400.0, xa, ya);
  axisXY(jd0 + 600.0 / 86400.0, xb, yb);
  axisXY(jd0, xm, ym);
  double vx = xb - xa, vy = yb - ya, vn = sqrt(vx * vx + vy * vy);
  double offX = e.gamma * (-vy / vn) - xm;
  double offY = e.gamma * ( vx / vn) - ym;

  double bestM = 1e9;  time_t bestT = 0;  LocalPt best = {0, 0, 0, 0};
  for (int i = -48; i <= 48; i++) {                // +/-4 h in 5 min steps
    time_t t = e.when + (time_t)i * 300;
    LocalPt p = solarLocalPoint(t, offX, offY, e.u, lat, lon);
    if (p.sinAlt > 0 && p.m < bestM) {
      bestM = p.m;
      bestT = t;
      best = p;
    }
  }
  if (bestT == 0) return r;                        // Sun never up during the eclipse window

  time_t c = bestT;                                // refine: +/-5 min in 30 s steps
  for (int i = -10; i <= 10; i++) {
    time_t t = c + (time_t)i * 30;
    LocalPt p = solarLocalPoint(t, offX, offY, e.u, lat, lon);
    if (p.sinAlt > 0 && p.m < bestM) {
      bestM = p.m;
      bestT = t;
      best = p;
    }
  }
  if (best.m >= best.L1) return r;                 // shadow never reaches you

  r.visible   = true;
  r.maxTime   = bestT;
  r.magnitude = (best.L1 - best.m) / (best.L1 + best.L2);
  r.sunAltDeg = asin(best.sinAlt) * RAD_TO_DEG;
  r.type = (best.m < fabs(best.L2)) ? (best.L2 < 0 ? "Total" : "Annular") : "Partial";
  return r;
}

typedef void (*SolarSkipCb)(const SolarEclipse&);

bool nextVisibleSolarEclipse(time_t now, double lat, double lon,
                             SolarEclipse &g, LocalSolar &loc,
                             SolarSkipCb onSkip = nullptr) {
  time_t t = now;
  for (int guard = 0; guard < 40; guard++) {
    SolarEclipse e;
    if (!nextSolarEclipse(t, e)) return false;
    LocalSolar l = solarEclipseLocal(e, lat, lon);
    if (l.visible) {
      g = e;
      loc = l;
      return true;
    }
    if (onSkip) onSkip(e);
    t = e.when + 86400;
  }
  return false;
}

void printEclipses(time_t now) {
  LunarEclipse le;  Visibility lv;
  if (nextVisibleLunarEclipse(now, latitude, longitude, le, lv, onLunarSkip, true))
    printWhen("NEXT VISIBLE: ", le.type, "lunar", le.when,
              lv == ECL_VISIBLE ? " (visible)" : " (partly visible)");

  SolarEclipse se;  LocalSolar ls;
  if (nextVisibleSolarEclipse(now, latitude, longitude, se, ls, onSolarSkip)) {
    char note[64];
    snprintf(note, sizeof note, " (here: %s, mag %.2f, Sun alt %.0f)", ls.type, ls.magnitude, ls.sunAltDeg);
    printWhen("NEXT VISIBLE: ", se.type, "solar", ls.maxTime, note);
  }
}

//void printEclipses(time_t now) {
//  LunarEclipse le;  Visibility lv;
//  if (nextVisibleLunarEclipse(now, latitude, longitude, le, lv, onLunarSkip, true))
//    printWhen("NEXT VISIBLE: ", le.type, "lunar", le.when,
//              lv == ECL_VISIBLE ? " (visible)" : " (partly visible)");
//
//  SolarEclipse se;  LocalSolar ls;
//  if (nextVisibleSolarEclipse(now, latitude, longitude, se, ls, onSolarSkip)) {
//    char note[64];
//    snprintf(note, sizeof note, " (here: %s, mag %.2f, Sun alt %.0f)", ls.type, ls.magnitude, ls.sunAltDeg);
//    printWhen("NEXT VISIBLE: ", se.type, "solar", ls.maxTime, note);
//  }
//}

//void printEclipses(time_t now) {
//  LunarEclipse le;  Visibility lv;
//  if (nextVisibleLunarEclipse(now, latitude, longitude, le, lv, onLunarSkip, true))
//    printWhen("NEXT VISIBLE: ", le.type, "lunar", le.when,
//              lv == ECL_VISIBLE ? " (visible)" : " (partly visible)");
//
//  SolarEclipse se;  LocalSolar ls;
//  if (nextVisibleSolarEclipse(now, latitude, longitude, se, ls, onSolarSkip)) {
//    char note[64];
//    snprintf(note, sizeof note, " (here: %s, mag %.2f, Sun alt %.0f)", ls.type, ls.magnitude, ls.sunAltDeg);
//    printWhen("NEXT VISIBLE: ", se.type, "solar", ls.maxTime, note);
//  }
//}

static void printWhen(const char *label, const char *type, const char *kind, time_t when, const char *note) {
  struct tm t; gmtime_r(&when, &t);
  Serial.printf("%s%s %s eclipse %04d-%02d-%02d %02d:%02d UTC%s\r\n", label, type, kind,
                t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, note);
}
static void onLunarSkip(const LunarEclipse &e, Visibility v) {
  printWhen("  skipped: ", e.type, "lunar", e.when, " (not visible here)");
}
static void onSolarSkip(const SolarEclipse &e) {
  printWhen("  skipped: ", e.type, "solar", e.when, " (not visible here)");
}

void calcBothEclilpses() {
  // Next Sun and Moon eclipse and Moon visibility check at eclipse time.

  /* Calculate and display upcoming eclipses */
  Serial.println("Starting Eclipse calls.");
  startMillis = millis();
  time_t now = time(nullptr);  // Get current time ONCE

  // ---------- LUNAR ECLIPSE ----------

  LunarEclipse le;

  if (nextLunarEclipse(now, le, true)) {

    struct tm t;
    gmtime_r(&le.when, &t);

    Visibility v = lunarEclipseVisibility(le, latitude, longitude);
    //      Serial.printf("v = %d\r\n", (int)v);   // 0 = NOT, 1 = PARTLY, 2 = VISIBLE
    //      for (int i = -3; i <= 3; i++)
    //        Serial.printf("  %+d min: alt %.1f\r\n", i * 30,
    //                      moonAltitudeDeg(le.when + i * 1800, latitude, longitude));

    Serial.printf(
      "%s lunar eclipse %04d-%02d-%02d %02d:%02d UTC (%s)\r\n",
      le.type,
      t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min,
      v == ECL_VISIBLE ? "visible" :
      v == ECL_PARTLY_VISIBLE ? "partly visible" :
      "not visible here"
    );
  }
  //    Serial.printf("lat = %.2f lon = %.2f alt = %.1f\r\n", latitude, longitude,
  //                  moonAltitudeDeg(le.when, latitude, longitude));

  // ---------- SOLAR ECLIPSE ----------

  SolarEclipse se;

  if (nextSolarEclipse(now, se)) {

    struct tm t;
    gmtime_r(&se.when, &t);

    Serial.printf(
      "%s solar eclipse %04d-%02d-%02d %02d:%02d UTC\r\n",
      se.type,
      t.tm_year + 1900,
      t.tm_mon + 1,
      t.tm_mday,
      t.tm_hour,
      t.tm_min
    );
  }
  printEclipses(now);
  Serial.printf("Eclipse calculations took %lu ms.\r\n", millis() - startMillis);
}

/*
  A few notes:

  double precision: Julian dates need a real 64-bit double.
  This is fine on ESP32, RP2040 and ARM boards, but on classic AVR boards (Uno/Nano)
  double is only 32-bit and the results would be off by hours or days.

  Accuracy: Expect a few minutes on the time of greatest eclipse and a small error
  on magnitude, which is plenty for a display.
  The ?T value is an approximation and drifts by under a second a year.

  Visibility: This tells you when an eclipse happens, not whether
  it's visible from your location. Visibility requires the Moon to be
  above the horizon at that moment, which you'd need a separate
  Moon altitude calculation for.

  Testing: Check it against published lists, such as NASA's eclipse
  catalog or timeanddate.com.
  Known test cases are the total eclipses of 2022-11-08 (~10:59 UTC)
  and 2025-03-14 (~06:59 UTC).

  Good news on the lunar visibility: it's only a small amount of code. The Moon's position to about 0.3° is a short formula, which is plenty for "is it above my horizon?" The whole thing should run in well under a second on the ESP32-S3, even with software-emulated doubles, since it only evaluates a few dozen lunations. You can run it every hour without splitting the work, or compute once a day and cache the result.

  Here is a complete replacement for the earlier code, with the solar predictor and the visibility check added. The lunar and solar predictors share one core, since Meeus chapter 54 covers both. I haven't compiled or run it.

  ```cpp
  #include <math.h>
  #include <time.h>

  static inline double sinD(double d) { return sin(d * DEG_TO_RAD); }
  static inline double cosD(double d) { return cos(d * DEG_TO_RAD); }

  // ---------- Shared core (Meeus ch. 54) ----------
  // k integer = new moon (solar eclipse), k + 0.5 = full moon (lunar eclipse).
  struct EclipseCore { double jde, gamma, u; };

  static bool eclipseCore(double k, bool solar, EclipseCore &c) {
  double T = k / 1236.85, T2 = T * T, T3 = T2 * T, T4 = T3 * T;

  double F = 160.7108 + 390.67050284 * k - 0.0016118 * T2 - 0.00000227 * T3 + 0.000000011 * T4;
  if (fabs(sinD(F)) > 0.36) return false;           // Moon too far from a node

  double JDE = 2451550.09766 + 29.530588861 * k + 0.00015437 * T2 - 0.000000150 * T3 + 0.00000000073 * T4;
  double E  = 1 - 0.002516 * T - 0.0000074 * T2;
  double M  = 2.5534 + 29.10535670 * k - 0.0000014 * T2 - 0.00000011 * T3;
  double Mp = 201.5643 + 385.81693528 * k + 0.0107582 * T2 + 0.00001238 * T3 - 0.000000058 * T4;
  double Om = 124.7746 - 1.56375588 * k + 0.0020672 * T2 + 0.00000215 * T3;
  double A1 = 299.77 + 0.107408 * k - 0.009173 * T2;

  // Only the first two coefficients differ between solar and lunar
  double cMp = solar ? -0.4075 : -0.4065;
  double cM  = solar ?  0.1721 :  0.1727;

  JDE += cMp * sinD(Mp) + cM * E * sinD(M)
       + 0.0161 * sinD(2 * Mp) - 0.0097 * sinD(2 * F)
       + 0.0073 * E * sinD(Mp - M) - 0.0050 * E * sinD(Mp + M)
       - 0.0023 * sinD(Mp - 2 * F) + 0.0021 * E * sinD(2 * M)
       + 0.0012 * sinD(Mp + 2 * F) + 0.0006 * E * sinD(2 * Mp + M)
       - 0.0004 * sinD(3 * Mp) - 0.0003 * E * sinD(M + 2 * F)
       + 0.0003 * sinD(A1) - 0.0002 * E * sinD(M - 2 * F)
       - 0.0002 * E * sinD(2 * Mp - M) - 0.0002 * sinD(Om);

  double P = 0.2070 * E * sinD(M) + 0.0024 * E * sinD(2 * M) - 0.0392 * sinD(Mp)
           + 0.0116 * sinD(2 * Mp) - 0.0073 * E * sinD(Mp + M)
           + 0.0067 * E * sinD(Mp - M) + 0.0118 * sinD(2 * F);
  double Q = 5.2207 - 0.0048 * E * cosD(M) + 0.0020 * E * cosD(2 * M)
           - 0.3299 * cosD(Mp) - 0.0060 * E * cosD(Mp + M) + 0.0041 * E * cosD(Mp - M);
  double W = fabs(cosD(F));

  c.jde   = JDE;
  c.gamma = (P * cosD(F) + Q * sinD(F)) * (1 - 0.0048 * W);
  c.u     = 0.0059 + 0.0046 * E * cosD(M) - 0.0182 * cosD(Mp)
          + 0.0004 * cosD(2 * Mp) - 0.0005 * cosD(M + Mp);
  return true;
  }

  static const double DELTA_T = 69.0;  // TT-UTC seconds, approx. for 2026-2027
  static time_t jdeToUnix(double jde) {
  return (time_t)llround((jde - 2440587.5) * 86400.0 - DELTA_T);
  }

  // ---------- Lunar ----------
  struct LunarEclipse {
  time_t when;
  const char* type;      // "Total", "Partial", "Penumbral"
  double umbralMag, penumbralMag;
  };

  static bool lunarEclipseForK(double k, LunarEclipse &out) {
  EclipseCore c;
  if (!eclipseCore(k, false, c)) return false;
  double ag = fabs(c.gamma);
  double penMag = (1.5573 + c.u - ag) / 0.5450;
  double umbMag = (1.0128 - c.u - ag) / 0.5450;
  if (penMag <= 0) return false;
  out.when = jdeToUnix(c.jde);
  out.umbralMag = umbMag;
  out.penumbralMag = penMag;
  out.type = (umbMag >= 1.0) ? "Total" : (umbMag > 0 ? "Partial" : "Penumbral");
  return true;
  }

  // Set minUmbralMag = 0 to skip penumbral-only eclipses.
  bool nextLunarEclipse(time_t now, LunarEclipse &out, bool includePenumbral = true) {
  double jd = now / 86400.0 + 2440587.5;
  int n0 = (int)floor((jd - 2451550.09766) / 29.530588861) - 1;
  for (int n = n0; n < n0 + 80; n++) {
    LunarEclipse e;
    if (lunarEclipseForK(n + 0.5, e) && e.when > now && (includePenumbral || e.umbralMag > 0)) {
      out = e; return true;
    }
  }
  return false;
  }

  // ---------- Solar ----------
  struct SolarEclipse {
  time_t when;
  const char* type;      // "Total", "Annular", "Hybrid", "Partial" (+ "(non-central)")
  double gamma;          // axis distance from Earth's centre; |gamma| < ~0.997 means central
  double partialMag;     // only meaningful for "Partial", else 0
  };

  static bool solarEclipseForK(double k, SolarEclipse &out) {
  EclipseCore c;
  if (!eclipseCore(k, true, c)) return false;
  double g = c.gamma, ag = fabs(g), u = c.u;
  if (ag > 1.5433 + u) return false;                // shadow misses Earth

  out.when = jdeToUnix(c.jde);
  out.gamma = g;
  out.partialMag = 0;
  if (ag < 0.9972) {                                // central eclipse
    if (u < 0) out.type = "Total";
    else if (u > 0.0047) out.type = "Annular";
    else out.type = (u < 0.00464 * sqrt(1 - g * g)) ? "Hybrid" : "Annular";
  } else if (ag < 0.9972 + fabs(u)) {               // axis grazes the limb
    out.type = (u < 0) ? "Total (non-central)" : "Annular (non-central)";
  } else {
    out.type = "Partial";
    out.partialMag = (1.5433 + u - ag) / (0.5461 + 2 * u);
  }
  return true;
  }

  bool nextSolarEclipse(time_t now, SolarEclipse &out) {
  double jd = now / 86400.0 + 2440587.5;
  int n0 = (int)floor((jd - 2451550.09766) / 29.530588861) - 1;
  for (int n = n0; n < n0 + 60; n++) {
    SolarEclipse e;
    if (solarEclipseForK((double)n, e) && e.when > now) { out = e; return true; }
  }
  return false;
  }

  // ---------- Moon altitude (low precision, ~0.3 deg) ----------
  // lonDeg: east positive.  Returns apparent altitude in degrees (parallax + refraction included).
  double moonAltitudeDeg(time_t t, double latDeg, double lonDeg) {
  double jd = t / 86400.0 + 2440587.5;
  double T  = (jd - 2451545.0) / 36525.0;

  double lam = 218.32 + 481267.881 * T
             + 6.29 * sinD(135.0 + 477198.87 * T) - 1.27 * sinD(259.3 - 413335.36 * T)
             + 0.66 * sinD(235.7 + 890534.22 * T) + 0.21 * sinD(269.9 + 954397.74 * T)
             - 0.19 * sinD(357.5 + 35999.05 * T)  - 0.11 * sinD(186.5 + 966404.03 * T);
  double bet = 5.13 * sinD(93.3 + 483202.02 * T) + 0.28 * sinD(228.2 + 960400.89 * T)
             - 0.28 * sinD(318.3 + 6003.15 * T)  - 0.17 * sinD(217.6 - 407332.21 * T);
  double par = 0.9508 + 0.0518 * cosD(135.0 + 477198.87 * T) + 0.0095 * cosD(259.3 - 413335.36 * T)
             + 0.0078 * cosD(235.7 + 890534.22 * T) + 0.0028 * cosD(269.9 + 954397.74 * T);

  double l = cosD(bet) * cosD(lam);
  double m = 0.9175 * cosD(bet) * sinD(lam) - 0.3978 * sinD(bet);
  double n = 0.3978 * cosD(bet) * sinD(lam) + 0.9175 * sinD(bet);
  double ra  = atan2(m, l) * RAD_TO_DEG;
  double dec = asin(n) * RAD_TO_DEG;

  double gmst = fmod(280.46061837 + 360.98564736629 * (jd - 2451545.0), 360.0);
  double ha   = gmst + lonDeg - ra;

  double sinAlt = sinD(latDeg) * sinD(dec) + cosD(latDeg) * cosD(dec) * cosD(ha);
  double alt = asin(sinAlt) * RAD_TO_DEG;
  alt -= par * cosD(alt);        // geocentric -> topocentric
  alt += 0.57;                   // rough refraction at the horizon
  return alt;
  }

  enum Visibility { NOT_VISIBLE, PARTLY_VISIBLE, VISIBLE };

  // Samples the Moon every 30 min from -90 to +90 min around greatest eclipse.
  Visibility lunarEclipseVisibility(const LunarEclipse &e, double latDeg, double lonDeg) {
  int up = 0;
  for (int i = -3; i <= 3; i++)
    if (moonAltitudeDeg(e.when + i * 1800, latDeg, lonDeg) > 0) up++;
  return up == 7 ? VISIBLE : (up == 0 ? NOT_VISIBLE : PARTLY_VISIBLE);
  }
  ```

  Usage:

  ```cpp
  time_t now = time(nullptr);

  LunarEclipse le;
  if (nextLunarEclipse(now, le, false)) {          // false = skip penumbral
  struct tm t; gmtime_r(&le.when, &t);
  Visibility v = lunarEclipseVisibility(le, latitude, longitude);
  Serial.printf("%s lunar eclipse %04d-%02d-%02d %02d:%02d UTC (%s)\r\n",
    le.type, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min,
    v == VISIBLE ? "visible" : v == PARTLY_VISIBLE ? "partly visible" : "not visible here");
  }

  SolarEclipse se;
  if (nextSolarEclipse(now, se)) {
  struct tm t; gmtime_r(&se.when, &t);
  Serial.printf("%s solar eclipse %04d-%02d-%02d %02d:%02d UTC\r\n",
    se.type, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min);
  }
  ```

  Some notes:

  - **Longitude sign:** `lonDeg` is positive east, so for you (Batac) it's roughly +120.6.
  - **Testing:** The Feb 6, 2027 annular eclipse should come out as the next solar eclipse from now,
                and the Aug 2, 2027 total eclipse should follow it. Compare the times with NASA's list.
                The Moon altitude function is worth spot-checking against a planetarium app or
                timeanddate.com's Moon page for your location.
  - **Visibility semantics:** For a lunar eclipse, the whole Moon is on the same side of the
                             Earth for everyone, so "Moon above the horizon" is all that matters,
                             which is why this check is cheap.
                             It doesn't account for weather or twilight,
                             and for penumbral eclipses the effect is too faint to see anyway.
  - **Solar visibility is a different story:** The Moon's shadow only touches a small part of Earth,
                                              so there's no cheap "is it up?" test.
                                              Seeing even a partial eclipse from your location needs
                                              the Besselian elements (the shadow geometry),
                                              plus a per-location calculation. That's doable,
                                              but it's a good deal more code, perhaps 100 to 150 lines.
                                              For a display, the type and date are probably enough,
                                              but I can add local visibility and magnitude if you want it.
  - **Skipping penumbral eclipses:** Passing `false` as the third argument to `nextLunarEclipse`
                                    does what the earlier one-line edit did.
*/

/* Calculate and display upcoming eclipses */
/* Calling process

  // Get current time ONCE
  time_t now = time(nullptr);

  // ---------- LUNAR ECLIPSE ----------

  LunarEclipse le;

  if (nextLunarEclipse(now, le, false)) {

  struct tm t;
  gmtime_r(&le.when, &t);

  Visibility v = lunarEclipseVisibility(le, latitude, longitude);

  Serial.printf(
    "%s lunar eclipse %04d-%02d-%02d %02d:%02d UTC (%s)\r\n",
    le.type,
    t.tm_year + 1900,
    t.tm_mon + 1,
    t.tm_mday,
    t.tm_hour,
    t.tm_min,
    v == VISIBLE ? "visible" :
    v == PARTLY_VISIBLE ? "partly visible" :
    "not visible here"
  );
  }

  // ---------- SOLAR ECLIPSE ----------

  SolarEclipse se;

  if (nextSolarEclipse(now, se)) {

  struct tm t;
  gmtime_r(&se.when, &t);

  Serial.printf(
    "%s solar eclipse %04d-%02d-%02d %02d:%02d UTC\r\n",
    se.type,
    t.tm_year + 1900,
    t.tm_mon + 1,
    t.tm_mday,
    t.tm_hour,
    t.tm_min
  );
  }

  End Calling process */

/*
  Lunar: the last argument to nextVisibleLunarEclipse is includePenumbral.
  Pass false if you want only "real" eclipses with a partial or total phase,
  since penumbral ones are hard to see by eye. The ECL_PARTLY_VISIBLE case means
  the Moon is above the horizon for only part of the ±90 minute window,
  so you'd catch just some of the eclipse.

  Solar time: the solar time shown is your local maximum, not the global greatest-eclipse time.
  If the Sun rises or sets during the eclipse, it's the moment of greatest eclipse while the Sun is still up,
  and the altitude in the printout will be small.
  Solar accuracy: this is a compact approximation, not full Besselian elements.
  I expect the time to be good to a few minutes and the magnitude to be good to a couple of hundredths.
  Tiny partial eclipses right at the edge of the visible region could be misclassified either way.
  Checking the solar part: compare against timeanddate.com's solar eclipse list for Batac.
  If a magnitude or time looks wrong, temporarily print offX and offY inside solarEclipseLocal.
  They should be well under about 0.5, since they're the correction between the rough Moon model
  and Meeus's gamma. Much larger values mean a bug somewhere, and I'd like to see the numbers.
  Run time: the solar scan is about 120 evaluations per eclipse, so a few milliseconds each.
  Even if it has to pass over several non-visible eclipses, it should stay well inside your once-an-hour budget.
*/
