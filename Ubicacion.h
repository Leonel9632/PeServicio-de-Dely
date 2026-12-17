#pragma once
#include <QString>
#include <cmath>

class Ubicacion
{
public:
    Ubicacion() = default;
    Ubicacion(double latitud, double longitud) : m_lat(latitud), m_lon(longitud) {}

    double latitud() const { return m_lat; }
    double longitud() const { return m_lon; }

    double distanciaA(const Ubicacion& otra) const
    {
        const double R = 6371.0;
        const double PI = 3.14159265358979323846;
        double lat1 = m_lat * PI / 180.0;
        double lat2 = otra.m_lat * PI / 180.0;
        double dLat = (otra.m_lat - m_lat) * PI / 180.0;
        double dLon = (otra.m_lon - m_lon) * PI / 180.0;
        double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
                   std::cos(lat1) * std::cos(lat2) *
                   std::sin(dLon / 2) * std::sin(dLon / 2);
        return R * 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
    }

    QString texto() const
    {
        return QString("(%1, %2)").arg(m_lat, 0, 'f', 5).arg(m_lon, 0, 'f', 5);
    }

private:
    double m_lat = 0.0;
    double m_lon = 0.0;
};
