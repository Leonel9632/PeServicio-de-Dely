#pragma once
#include <QString>

class Vehiculo
{
public:
    Vehiculo() = default;
    Vehiculo(const QString& tipo, const QString& placa) : m_tipo(tipo), m_placa(placa) {}
    const QString& tipo() const { return m_tipo; }
    const QString& placa() const { return m_placa; }
    QString texto() const { return m_tipo + " (" + m_placa + ")"; }
private:
    QString m_tipo;
    QString m_placa;
};
