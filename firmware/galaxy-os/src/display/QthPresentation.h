#pragma once
#include <ctype.h>
#include <math.h>
#include <string.h>

// Receiver UI only. Maidenhead cell centres, not precise transmitter positions.
// Neither local station location nor these calculations affect decoder timing.
namespace QthPresentation {
inline bool validLocator(const char* value) {
  if (!value) return false;
  const size_t n = strlen(value);
  if (n != 4 && n != 6) return false;
  const int a = toupper(static_cast<unsigned char>(value[0]));
  const int b = toupper(static_cast<unsigned char>(value[1]));
  if (a < 'A' || a > 'R' || b < 'A' || b > 'R' ||
      value[2] < '0' || value[2] > '9' || value[3] < '0' || value[3] > '9') return false;
  if (n == 4) return true;
  const int c = toupper(static_cast<unsigned char>(value[4]));
  const int d = toupper(static_cast<unsigned char>(value[5]));
  return c >= 'A' && c <= 'X' && d >= 'A' && d <= 'X';
}
inline bool receivedLocator(const char* value) {
  // RR73 is the standard FT8 sign-off, not a received station location.
  return validLocator(value) && strcmp(value, "RR73") != 0;
}
inline bool locatorCenter(const char* value, double& lat, double& lon) {
  if (!validLocator(value)) return false;
  lon = -180.0 + (toupper(static_cast<unsigned char>(value[0])) - 'A') * 20.0 + (value[2] - '0') * 2.0;
  lat = -90.0 + (toupper(static_cast<unsigned char>(value[1])) - 'A') * 10.0 + (value[3] - '0');
  if (strlen(value) == 6) {
    lon += (toupper(static_cast<unsigned char>(value[4])) - 'A' + 0.5) * (2.0 / 24.0);
    lat += (toupper(static_cast<unsigned char>(value[5])) - 'A' + 0.5) / 24.0;
  } else {
    lon += 1.0; lat += 0.5;
  }
  return true;
}
inline int distanceKm(double lat1, double lon1, double lat2, double lon2) {
  constexpr double rad = 0.017453292519943295;
  const double dLat = (lat1-lat2)*rad, dLon = (lon1-lon2)*rad;
  const double a = sin(dLat/2)*sin(dLat/2)+cos(lat1*rad)*cos(lat2*rad)*sin(dLon/2)*sin(dLon/2);
  const double bounded = a < 0.0 ? 0.0 : (a > 1.0 ? 1.0 : a);
  return static_cast<int>(6371.0*2.0*atan2(sqrt(bounded),sqrt(1.0-bounded))+0.5);
}
inline bool distanceFromLocator(const char* local, const char* remote, int& km) {
  double qLat,qLon,sLat,sLon;
  if (!locatorCenter(local,qLat,qLon) || !receivedLocator(remote) ||
      !locatorCenter(remote,sLat,sLon)) return false;
  km = distanceKm(qLat,qLon,sLat,sLon);
  return true;
}
inline bool distanceFromPoint(const char* local, double lat, double lon, int& km) {
  double qLat,qLon;
  if (!locatorCenter(local,qLat,qLon)) return false;
  km = distanceKm(qLat,qLon,lat,lon);
  return true;
}
}
