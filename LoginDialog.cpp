#include "LoginDialog.h"
#include "DeliveryController.h"
#include "RegistroDialog.h"
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>

LoginDialog::LoginDialog(DeliveryController* controlador, QWidget* parent)
    : QDialog(parent), m_ctrl(controlador)
{
    setWindowTitle("PeServicio de Dely");
    setMinimumWidth(340);

    auto* titulo = new QLabel("<h1>PeDelivery</h1>");
    titulo->setAlignment(Qt::AlignCenter);

    m_usuario = new QLineEdit;
    m_usuario->setPlaceholderText("Usuario");
    m_clave = new QLineEdit;
    m_clave->setPlaceholderText("Contraseña");
    m_clave->setEchoMode(QLineEdit::Password);

    auto* form = new QFormLayout;
    form->addRow("Usuario:", m_usuario);
    form->addRow("Contraseña:", m_clave);

    m_lblError = new QLabel;
    m_lblError->setStyleSheet("color:#c0392b;");
    m_lblError->setAlignment(Qt::AlignCenter);

    auto* btnIngresar = new QPushButton("Ingresar");
    btnIngresar->setDefault(true);
    auto* btnCancelar = new QPushButton("Cancelar");
    auto* botones = new QHBoxLayout;
    auto* btnCrear = new QPushButton("Registrarse");
    botones->addWidget(btnCrear);
    botones->addStretch();
    botones->addWidget(btnCancelar);
    botones->addWidget(btnIngresar);

    auto* lay = new QVBoxLayout(this);
    lay->addWidget(titulo);
    lay->addLayout(form);
    lay->addWidget(m_lblError);
    lay->addLayout(botones);

    connect(btnIngresar, &QPushButton::clicked, this, &LoginDialog::intentarIngreso);
    connect(m_clave, &QLineEdit::returnPressed, this, &LoginDialog::intentarIngreso);
    connect(btnCrear, &QPushButton::clicked, this, [this]
    {
        RegistroDialog registro(m_ctrl, this);
        if (registro.exec() == QDialog::Accepted) accept();
    });
    connect(btnCancelar, &QPushButton::clicked, this, &QDialog::reject);
}

void LoginDialog::intentarIngreso()
{
    if (m_ctrl->iniciarSesion(m_usuario->text(), m_clave->text()))
    {
        accept();
        return;
    }
    m_intentos++;
    m_clave->clear();
    if (m_intentos >= 3) { reject(); return; }
    m_lblError->setText(QString("%1 Intentos restantes: %2")
                            .arg(m_ctrl->ultimoError()).arg(3 - m_intentos));
    m_clave->setFocus();
}
