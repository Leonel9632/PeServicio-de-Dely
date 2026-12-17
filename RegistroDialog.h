#pragma once
#include <QDialog>

class DeliveryController;
class QLineEdit;
class QDoubleSpinBox;
class QLabel;

class RegistroDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RegistroDialog(DeliveryController* controlador, QWidget* parent = nullptr);
private slots:
    void registrar();
private:
    DeliveryController* m_ctrl;
    QLineEdit *m_nombre, *m_telefono, *m_usuario, *m_clave, *m_confirmar;
    QDoubleSpinBox *m_lat, *m_lon;
    QLabel* m_lblError;
};
