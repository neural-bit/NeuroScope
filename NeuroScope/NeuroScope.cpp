#include "NeuroScope.h"
#include "Scope.h" 

NeuroScope::NeuroScope(QWidget* parent) : QMainWindow(parent)
{
    _ui.setupUi(this);
    
    _scopeWidget = new Scope(this);
    _scopeWidget->setSampleRate(250);
    setCentralWidget(_scopeWidget);

    _ipc = new IPCReader();
    bool b = connect(_ipc, &IPCReader::newSamples, _scopeWidget, &Scope::appendSamples);
    _ipc->start();
}

NeuroScope::~NeuroScope()
{
    delete _ipc;
}

