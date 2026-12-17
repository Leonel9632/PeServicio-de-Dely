#include "RegistroDialog.h"
#include "DeliveryController.h"
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>

RegistroDialog::RegistroDialog(DeliveryController* controlador, QWidget* parent)
    : QDialog(parent), m_ctrl(controlador)
{
    setWindowTitle("Crear cuenta de cliente");
    setMinimumWidth(380);

    m_nombre = new QLineEdit;
    m_telefono = new QLineEdit;
    m_usuario = new QLineEdit;
    m_clave = new QLineEdit;
    m_clave->setEchoMode(QLineEdit::Password);
    m_confirmar = new QLineEdit;
    m_confirmar->setEchoMode(QLineEdit::Password);
    m_lat = new QDoubleSpinBox;
    m_lat->setRange(-90, 90);
    m_lat->setDecimals(6);
    m_lon = new QDoubleSpinBox;
    m_lon->setRange(-180, 180);
    m_lon->setDecimals(6);

    auto* form = new QFormLayout;
    form->addRow("Nombre:", m_nombre);
    form->addRow("Telefono:", m_telefono);
    form->addRow("Latitud GPS:", m_lat);
    form->addRow("Longitud GPS:", m_lon);
    form->addRow("Usuario:", m_usuario);
    form->addRow("Contraseña:", m_clave);
    form->addRow("Repetir contraseña:", m_confirmar);

    m_lblError = new QLabel;
    m_lblError->setStyleSheet("color:#c0392b;");
    m_lblError->setWordWrap(true);

    auto* btnRegistrar = new QPushButton("Registrar");
    btnRegistrar->setDefault(true);
    auto* btnCancelar = new QPushButton("Cancelar");
    auto* botones = new QHBoxLayout;
    botones->addStretch();
    botones->addWidget(btnCancelar);
    botones->addWidget(btnRegistrar);

    auto* lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addWidget(m_lblError);
    lay->addLayout(botones);

    connect(btnRegistrar, &QPushButton::clicked, this, &RegistroDialog::registrar);
    connect(btnCancelar, &QPushButton::clicked, this, &QDialog::reject);
}

void RegistroDialog::registrar()
{
    if (m_clave->text() != m_confirmar->text())
    {
        m_lblError->setText("Las contraseñas no coinciden.");
        return;
    }
    if (!m_ctrl->registrarCuentaCliente(m_nombre->text(), m_telefono->text(), m_lat->value(), m_lon->value(),
                                        m_usuario->text(), m_clave->text()))
    {
        m_lblError->setText(m_ctrl->ultimoError());
        return;
    }
    accept();
}
