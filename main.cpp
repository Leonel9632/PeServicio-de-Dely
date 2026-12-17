#include <QApplication>
#include <QMessageBox>
#include <QCoreApplication>
#include "DeliveryController.h"
#include "LoginDialog.h"
#include "MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    DeliveryController controlador;
    if (!controlador.iniciar(QCoreApplication::applicationDirPath() + "/delivery.db"))
    {
        QMessageBox::critical(nullptr, "Error de base de datos", controlador.ultimoError());
        return 1;
    }

    while (true)
    {
        LoginDialog login(&controlador);
        if (login.exec() != QDialog::Accepted) break;       // cancelado o 3 intentos fallidos

        MainWindow ventana(&controlador);
        ventana.show();
        app.exec();

        bool volverAlLogin = ventana.cerrarSesionSolicitada();
        controlador.cerrarSesion();
        if (!volverAlLogin) break;
    }
    return 0;
}
