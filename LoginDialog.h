#pragma once
#include <QDialog>

class DeliveryController;
class QLineEdit;
class QLabel;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(DeliveryController* controlador, QWidget* parent = nullptr);
private slots:
    void intentarIngreso();
private:
    DeliveryController* m_ctrl;
    QLineEdit* m_usuario;
    QLineEdit* m_clave;
    QLabel* m_lblError;
    int m_intentos = 0;
};
