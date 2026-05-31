#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_NeuroScope.h"
#include "IPCReader.h"

class Scope;

class NeuroScope : public QMainWindow
{
    Q_OBJECT

public:
    NeuroScope(QWidget *parent = nullptr);
    ~NeuroScope();

private:
    Ui::NeuroScopeClass _ui;
    IPCReader* _ipc = nullptr;
    Scope* _scopeWidget = nullptr;
};

