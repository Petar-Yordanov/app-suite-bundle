#include "controller.hpp"
#include "desktop_integration.hpp"
#include "diagnostics.hpp"
#include <QCoreApplication>
#include <QApplication>
#include <QMessageBox>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTextStream>
#include <QStandardPaths>
#include <QDir>
#include <iostream>
int main(int argc,char** argv){
    QCoreApplication::setOrganizationName("SSDHealth");
    QCoreApplication::setApplicationName("SSDHealth");
    bool diagnose=false, json=false;
    for(int i=1;i<argc;++i){
        const QString argument=QString::fromLocal8Bit(argv[i]);
        if(argument=="--diagnose")diagnose=true;
        else if(argument=="--json")json=true;
        else if(argument=="--help" || argument=="-h"){
            std::cout<<"SSDHealth [--diagnose [--json]]\n";
            return 0;
        }else{
            std::cerr<<"Unknown argument: "<<argument.toStdString()<<"\n";
            return 2;
        }
    }
    if(json&&!diagnose){
        std::cerr<<"--json requires --diagnose\n";
        return 2;
    }
    if(diagnose){
        // No Monitor or history database is constructed in diagnostic mode.
        QCoreApplication app(argc,argv);
        try{
            const auto report=ssd::collectDiagnostics();
            if(json)std::cout<<ssd::diagnosticsJson(report)<<'\n';
            else std::cout<<ssd::diagnosticsText(report);
            return 0;
        }catch(const std::exception& error){
            std::cerr<<"SSDHealth diagnostics: "<<error.what()<<'\n';
            return 1;
        }
    }
    qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");
    QApplication app(argc,argv);
    try{
        Controller controller;
        DesktopIntegration desktop(controller);
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("monitor",&controller);
        engine.rootContext()->setContextProperty("desktop",&desktop);
        engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
        if(engine.rootObjects().isEmpty())return 1;
        auto* window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        if(!window)return 1;
        desktop.attachWindow(window);
        return app.exec();
    }catch(const std::exception& error){
        QMessageBox::critical(nullptr,"SSDHealth could not start",QString::fromUtf8(error.what()));
        return 1;
    }
}
