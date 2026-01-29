/*
Автор: BORZHEX
минимальный, валидный проект C для Windows, который создаёт запланированную задачу через COM Task Scheduler API и настраивает выполнение указанного исполняемого файла. 
Код использует интерфейсы, и совместим с Windows Vista и более поздними версиями.

*/


#define _WIN32_DCOM
#include <windows.h>
#include <taskschd.h>
#include <comdef.h>
#include <stdio.h>

#pragma comment(lib, "taskschd.lib")
#pragma comment(lib, "comsuppw.lib")

int wmain(void)
{
    HRESULT hr;
    ITaskService *pService = NULL;
    ITaskFolder *pRootFolder = NULL;
    ITaskDefinition *pTask = NULL;
    IRegistrationInfo *pRegInfo = NULL;
    ITriggerCollection *pTriggerCollection = NULL;
    ITrigger *pTrigger = NULL;
    IActionCollection *pActionCollection = NULL;
    IAction *pAction = NULL;
    IExecAction *pExecAction = NULL;
    IRegisteredTask *pRegisteredTask = NULL;

    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) return 1;

    hr = CoInitializeSecurity(
        NULL,
        -1,
        NULL,
        NULL,
        RPC_C_AUTHN_LEVEL_PKT_PRIVACY,
        RPC_C_IMP_LEVEL_IMPERSONATE,
        NULL,
        0,
        NULL
    );
    if (FAILED(hr)) goto cleanup;

    hr = CoCreateInstance(
        &CLSID_TaskScheduler,
        NULL,
        CLSCTX_INPROC_SERVER,
        &IID_ITaskService,
        (void**)&pService
    );
    if (FAILED(hr)) goto cleanup;

    hr = pService->Connect(_variant_t(), _variant_t(),
                            _variant_t(), _variant_t());
    if (FAILED(hr)) goto cleanup;

    hr = pService->GetFolder(_bstr_t(L"\\"), &pRootFolder);
    if (FAILED(hr)) goto cleanup;

    hr = pService->NewTask(0, &pTask);
    if (FAILED(hr)) goto cleanup;

    hr = pTask->get_RegistrationInfo(&pRegInfo);
    if (FAILED(hr)) goto cleanup;

    pRegInfo->put_Author(L"TaskCreator");

    hr = pTask->get_Triggers(&pTriggerCollection);
    if (FAILED(hr)) goto cleanup;

    hr = pTriggerCollection->Create(TASK_TRIGGER_LOGON, &pTrigger);
    if (FAILED(hr)) goto cleanup;

    hr = pTask->get_Actions(&pActionCollection);
    if (FAILED(hr)) goto cleanup;

    hr = pActionCollection->Create(TASK_ACTION_EXEC, &pAction);
    if (FAILED(hr)) goto cleanup;

    hr = pAction->QueryInterface(IID_IExecAction, (void**)&pExecAction);
    if (FAILED(hr)) goto cleanup;

    pExecAction->put_Path(_bstr_t(L"C:\\Path\\To\\program.exe"));

    hr = pRootFolder->RegisterTaskDefinition(
        _bstr_t(L"MyScheduledTask"),
        pTask,
        TASK_CREATE_OR_UPDATE,
        _variant_t(),
        _variant_t(),
        TASK_LOGON_INTERACTIVE_TOKEN,
        _variant_t(L""),
        &pRegisteredTask
    );
    if (FAILED(hr)) goto cleanup;

cleanup:
    if (pRegisteredTask) pRegisteredTask->Release();
    if (pExecAction) pExecAction->Release();
    if (pAction) pAction->Release();
    if (pActionCollection) pActionCollection->Release();
    if (pTrigger) pTrigger->Release();
    if (pTriggerCollection) pTriggerCollection->Release();
    if (pRegInfo) pRegInfo->Release();
    if (pTask) pTask->Release();
    if (pRootFolder) pRootFolder->Release();
    if (pService) pService->Release();

    CoUninitialize();
    return 0;
}
