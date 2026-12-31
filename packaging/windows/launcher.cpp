// The root executable only starts the Qt program alongside its DLLs.
// Keep arguments and exit status intact, including CI switches and Unicode paths.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cwchar>

int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int){
  wchar_t path[32768], command[32768];
  auto n=GetModuleFileNameW(nullptr,path,32768);
  auto error=[](){
    MessageBoxW(nullptr,L"No se pudo iniciar DOCapture. Comprueba que la carpeta runtime está completa.",
                L"DOCapture",MB_OK|MB_ICONERROR);
    return 2;
  };
  if(!n || n>=32768)return error();
  auto slash=wcsrchr(path,L'\\');
  if(!slash)return error();
  const wchar_t suffix[]=L"runtime\\DOCapture-core.exe";
  if(size_t(slash-path)+1+sizeof(suffix)/sizeof(wchar_t)>32768)return error();
  wcscpy(slash+1,suffix);
  const wchar_t* args=GetCommandLineW();
  if(*args==L'"'){
    ++args;while(*args && *args!=L'"')++args;
    if(*args)++args;
  }else while(*args && *args!=L' ' && *args!=L'\t')++args;
  if(wcslen(path)+wcslen(args)+3>=32768)return error();
  command[0]=L'"';wcscpy(command+1,path);wcscat(command,L"\"");wcscat(command,args);
  STARTUPINFOW startup{};startup.cb=sizeof(startup);
  PROCESS_INFORMATION process{};
  if(!CreateProcessW(path,command,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process))
    return error();
  CloseHandle(process.hThread);
  // Only test launches wait, so the tray keeps just the actual editor process.
  const bool wait=wcsstr(args,L"--check-") || wcsstr(args,L"--self-test");
  DWORD code=0;
  if(wait){
    WaitForSingleObject(process.hProcess,INFINITE);
    if(!GetExitCodeProcess(process.hProcess,&code))code=2;
  }
  CloseHandle(process.hProcess);
  return int(code);
}
