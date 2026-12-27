#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>  // COM IUnknown declarations needed by commdlg.h
#include <propidl.h> // PROPID and imaging property types used by GDI+
#include <commctrl.h>
#include <uxtheme.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <filesystem>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <cstdint>
#include <cwctype>
#include <sstream>
namespace fs = std::filesystem;
static HWND win, tree, list, status;
static HWND explorerButtons[7]{};
static HFONT explorerFont=nullptr, explorerSmallFont=nullptr;
static ULONG_PTR explorerGdiToken=0;
static HIMAGELIST rowHeightImages=nullptr;
static fs::path imagePath, workDir, toolPath, embeddedToolDir;
static fs::path currentDir;
static uint64_t imageSize=0;
static DWORD blockSize=4096, pageSize=256;
static bool dirty=false;
static constexpr int ID_TREE=100, ID_LIST=101, ID_OPEN=200, ID_SAVE=201, ID_SAVEAS=202, ID_ADD=203, ID_FOLDER=204, ID_DELETE=205, ID_EXPORT=206, ID_RENAME=207, ID_TOOL=208, ID_REFRESH=209, ID_FLASH=210;
static std::wstring quote(const std::wstring &s){return L"\""+s+L"\"";}
static void alert(const std::wstring &s, UINT flags=MB_ICONERROR){MessageBoxW(win,s.c_str(),L"LittleFS Explorer",MB_OK|flags);}
static std::wstring errorText(DWORD code){wchar_t *p=nullptr;FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,code,0,(LPWSTR)&p,0,nullptr);std::wstring s=p?p:L"Unknown error";if(p)LocalFree(p);return s;}
// mklittlefs.exe is embedded as RCDATA resource 101 during the build.
static bool prepareEmbeddedTool(){
 HRSRC res=FindResourceW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101),RT_RCDATA);
 if(!res){alert(L"Embedded mklittlefs resource is missing. Rebuild using make and supply mklittlefs.exe at build time.");return false;}
 HGLOBAL data=LoadResource(GetModuleHandleW(nullptr),res);
 DWORD len=SizeofResource(GetModuleHandleW(nullptr),res);
 const void* bytes=data?LockResource(data):nullptr;
 if(!bytes||!len){alert(L"Cannot load embedded mklittlefs utility.");return false;}
 embeddedToolDir=fs::temp_directory_path()/(L"LittleFSExplorer_tool_"+std::to_wstring(GetCurrentProcessId()));
 std::error_code ec;fs::create_directories(embeddedToolDir,ec);
 if(ec){alert(L"Cannot create temporary folder for embedded utility.");return false;}
 toolPath=embeddedToolDir/L"mklittlefs.exe";
 HANDLE out=CreateFileW(toolPath.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(out==INVALID_HANDLE_VALUE){alert(L"Cannot write embedded utility: "+errorText(GetLastError()));return false;}
 DWORD written=0;BOOL ok=WriteFile(out,bytes,len,&written,nullptr);CloseHandle(out);
 if(!ok||written!=len){alert(L"Failed to extract embedded utility.");return false;}
 return true;
}
static bool runTool(const std::wstring &args,const fs::path &cwd){
 if(toolPath.empty()||!fs::exists(toolPath)){if(!prepareEmbeddedTool())return false;}
 std::wstring cmd=quote(toolPath.wstring())+L" "+args;
 fs::path logPath=fs::temp_directory_path()/(L"LittleFSExplorer_mklittlefs_"+std::to_wstring(GetCurrentProcessId())+L".log");
 SECURITY_ATTRIBUTES sa{};sa.nLength=sizeof(sa);sa.bInheritHandle=TRUE;
 HANDLE log=CreateFileW(logPath.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(log==INVALID_HANDLE_VALUE){alert(L"Cannot create diagnostic log:\n"+errorText(GetLastError()));return false;}
 STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdOutput=log;si.hStdError=log;si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
 PROCESS_INFORMATION pi{};
 std::vector<wchar_t> buffer(cmd.begin(),cmd.end());buffer.push_back(0);
 BOOL ok=CreateProcessW(toolPath.c_str(),buffer.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,cwd.c_str(),&si,&pi);
 if(!ok){DWORD e=GetLastError();CloseHandle(log);alert(L"Could not run mklittlefs.exe:\n"+errorText(e));return false;}
 WaitForSingleObject(pi.hProcess,INFINITE);DWORD ec=1;GetExitCodeProcess(pi.hProcess,&ec);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);CloseHandle(log);
 if(ec){
  std::ifstream f(logPath,std::ios::binary);std::string raw((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
  if(raw.size()>12000)raw.resize(12000);
  // mklittlefs prints ordinary ASCII diagnostics; replace non-ASCII bytes safely.
  std::wstring details;for(unsigned char c:raw)details.push_back((c>=32||c=='\n'||c=='\r'||c=='\t')?wchar_t(c):L'?');
  if(details.empty())details=L"(mklittlefs printed no diagnostic output)";
  alert(L"mklittlefs failed (exit code "+std::to_wstring(ec)+L").\n\nCommand:\n"+cmd+L"\n\nOutput:\n"+details+L"\n\nLog: "+logPath.wstring());return false;
 }
 std::error_code err;fs::remove(logPath,err);
 return true;
}
static bool chooseFile(fs::path &out,bool save,const wchar_t*filter,const wchar_t*defaultExt=nullptr){
 wchar_t name[32768]={};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=win;of.lpstrFile=name;of.nMaxFile=32768;of.lpstrFilter=filter;of.lpstrDefExt=defaultExt;of.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if (!(save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of))) return false;
 out = name;
 return true;
}
static bool chooseFolder(fs::path &out){BROWSEINFOW bi{};bi.hwndOwner=win;bi.lpszTitle=L"Choose destination folder";bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;PIDLIST_ABSOLUTE pid=SHBrowseForFolderW(&bi);if(!pid)return false;wchar_t buf[MAX_PATH];BOOL ok=SHGetPathFromIDListW(pid,buf);CoTaskMemFree(pid);if(ok)out=buf;return !!ok;}
static std::wstring relativeName(const fs::path &p){try{return L"/"+fs::relative(p,workDir).generic_wstring();}catch(...){return L"/";}}
static bool safeName(const std::wstring &n){if(n.empty()||n==L"."||n==L"..")return false;return n.find_first_of(L"\\/:*?\"<>|")==std::wstring::npos && n.back()!=L'.' && n.back()!=L' ';}
static void setStatus(){std::wstring s=imagePath.empty()?L"Open a LittleFS image to begin":imagePath.wstring()+(dirty?L"  [modified - not saved]":L"  [saved]")+L"   |   "+relativeName(currentDir);SetWindowTextW(status,s.c_str());SetWindowTextW(win,(L"LittleFS Explorer"+(dirty?std::wstring(L" *"):std::wstring())+(imagePath.empty()?L"":L" - "+imagePath.filename().wstring())).c_str());}
static void markDirty(){dirty=true;setStatus();}
static void addTreeNode(HTREEITEM parent,const fs::path &p){TVINSERTSTRUCTW ins{};ins.hParent=parent;ins.hInsertAfter=TVI_LAST;std::wstring name=p==workDir?L"/":p.filename().wstring();ins.item.mask=TVIF_TEXT;ins.item.pszText=name.data();HTREEITEM node=(HTREEITEM)SendMessageW(tree,TVM_INSERTITEMW,0,(LPARAM)&ins);std::vector<fs::path> children;try{for(const auto&e:fs::directory_iterator(p))if(e.is_directory())children.push_back(e.path());}catch(...){}std::sort(children.begin(),children.end());for(auto &c:children)addTreeNode(node,c);}
static fs::path pathFromTree(HTREEITEM item){std::vector<std::wstring> chunks;while(item){wchar_t name[512]={};TVITEMW ti{};ti.mask=TVIF_TEXT;ti.hItem=item;ti.pszText=name;ti.cchTextMax=512;TreeView_GetItem(tree,&ti);if(wcscmp(name,L"/")!=0)chunks.push_back(name);item=TreeView_GetParent(tree,item);}fs::path p=workDir;for(auto i=chunks.rbegin();i!=chunks.rend();++i)p/=*i;return p;}
static void refreshList(){ListView_DeleteAllItems(list);if(workDir.empty()||!fs::exists(currentDir))return;std::vector<fs::directory_entry> entries;try{for(auto &e:fs::directory_iterator(currentDir))entries.push_back(e);}catch(...){}std::sort(entries.begin(),entries.end(),[](auto &a,auto &b){if(a.is_directory()!=b.is_directory())return a.is_directory();return a.path().filename()<b.path().filename();});int i=0;for(auto &e:entries){std::wstring name=e.path().filename().wstring();LVITEMW li{};li.mask=LVIF_TEXT;li.iItem=i;li.pszText=name.data();ListView_InsertItem(list,&li);std::wstring kind=e.is_directory()?L"Folder":L"File";ListView_SetItemText(list,i,1,kind.data());std::wstring size=e.is_regular_file()?std::to_wstring(e.file_size()):L"";ListView_SetItemText(list,i,2,size.data());++i;}setStatus();}
static void refreshAll(){if(!workDir.empty()&&!fs::exists(currentDir))currentDir=workDir;TreeView_DeleteAllItems(tree);if(!workDir.empty()&&fs::exists(workDir)){addTreeNode(TVI_ROOT,workDir);HTREEITEM root=TreeView_GetRoot(tree);TreeView_Expand(tree,root,TVE_EXPAND);}refreshList();}
static fs::path selected(){int i=ListView_GetNextItem(list,-1,LVNI_SELECTED);if(i<0)return {};wchar_t text[32768]={};ListView_GetItemText(list,i,0,text,32768);return currentDir/text;}
static bool ready(){if(workDir.empty()){alert(L"Open an image first.",MB_ICONINFORMATION);return false;}return true;}
static bool confirmDiscard(){return !dirty || MessageBoxW(win,L"You have unsaved changes. Discard them?",L"Unsaved changes",MB_YESNO|MB_ICONWARNING)==IDYES;}
static bool load(const fs::path &p){
 if(!confirmDiscard())return false;
 std::error_code ec;uint64_t sz=fs::file_size(p,ec);if(ec||sz==0||sz%blockSize){alert(L"Image size must be a nonzero multiple of the block size (4096). Check the selected file and configuration.");return false;}
 fs::path tmp=fs::temp_directory_path()/ (L"LittleFSExplorer_"+std::to_wstring(GetCurrentProcessId()));fs::remove_all(tmp,ec);if(!fs::create_directories(tmp,ec)){alert(L"Could not create temporary workspace.");return false;}
 fs::create_directories(tmp/L"files",ec);
 std::wstring args=std::wstring(L"-u files")+L" -b "+std::to_wstring(blockSize)+L" -p "+std::to_wstring(pageSize)+L" -s "+std::to_wstring(sz)+L" "+quote(p.wstring());
 if(!runTool(args,tmp)){fs::remove_all(tmp,ec);return false;}
 fs::path extracted=tmp/L"files";
 workDir=extracted;imagePath=p;imageSize=sz;currentDir=workDir;dirty=false;refreshAll();return true;
}
static bool writeImage(fs::path output){if(!ready())return false;std::error_code ec;fs::path tmp=output;tmp+=L".building.tmp";fs::remove(tmp,ec);
 auto args=std::wstring(L"-c files")+L" -b "+std::to_wstring(blockSize)+L" -p "+std::to_wstring(pageSize)+L" -s "+std::to_wstring(imageSize)+L" "+quote(tmp.wstring());
 if(!runTool(args,workDir.parent_path())){fs::remove(tmp,ec);return false;}if(fs::file_size(tmp,ec)!=imageSize||ec){fs::remove(tmp,ec);alert(L"Rebuilt image size mismatch. Output was not written.");return false;}
 // Verify the generated file can be mounted/unpacked before publishing it.
 fs::path verify=fs::temp_directory_path()/(L"LittleFSExplorer_verify_"+std::to_wstring(GetCurrentProcessId()));fs::remove_all(verify,ec);fs::create_directories(verify/L"files",ec);
 bool valid=runTool(std::wstring(L"-u files")+L" -b "+std::to_wstring(blockSize)+L" -p "+std::to_wstring(pageSize)+L" -s "+std::to_wstring(imageSize)+L" "+quote(tmp.wstring()),verify);fs::remove_all(verify,ec);
 if(!valid){fs::remove(tmp,ec);return false;}
 if(fs::exists(output)){fs::path backup=output;backup+=L".bak";fs::copy_file(output,backup,fs::copy_options::overwrite_existing,ec);if(ec){fs::remove(tmp,ec);alert(L"Could not create a .bak backup.");return false;}}
 fs::rename(tmp,output,ec);if(ec){fs::copy_file(tmp,output,fs::copy_options::overwrite_existing,ec);fs::remove(tmp);if(ec){alert(L"Failed to write image.");return false;}}
 imagePath=output;dirty=false;setStatus();alert(L"Image saved successfully:\n"+output.wstring()+L"\n\nSize and basic extraction verified.",MB_ICONINFORMATION);return true;
}
static void addFiles(){if(!ready())return;wchar_t buffer[65536]={};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=win;of.lpstrFile=buffer;of.nMaxFile=65536;of.lpstrFilter=L"All files\0*.*\0\0";of.Flags=OFN_EXPLORER|OFN_ALLOWMULTISELECT|OFN_FILEMUSTEXIST; if(!GetOpenFileNameW(&of))return;fs::path first=buffer;const wchar_t *q=buffer+wcslen(buffer)+1;std::vector<fs::path> paths;if(!*q)paths.push_back(first);else while(*q){paths.push_back(first/q);q+=wcslen(q)+1;}for(auto &p:paths){std::error_code ec;fs::path dst=currentDir/p.filename();if(fs::exists(dst)&&MessageBoxW(win,(L"Overwrite "+dst.filename().wstring()+L"?").c_str(),L"File exists",MB_YESNO|MB_ICONQUESTION)!=IDYES)continue;fs::copy_file(p,dst,fs::copy_options::overwrite_existing,ec);if(ec)alert(L"Failed to add: "+p.wstring());else markDirty();}refreshList();}
static bool askName(const wchar_t*caption,std::wstring &value){struct State {std::wstring *v;bool accepted=false;};State st{&value};const wchar_t*cls=L"LittleFSNamePrompt";static bool reg=false;if(!reg){WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=cls;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpfnWndProc=[](HWND h,UINT m,WPARAM w,LPARAM l)->LRESULT {if(m==WM_CREATE){auto st=(State*)((CREATESTRUCTW*)l)->lpCreateParams;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)st);CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",st->v->c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,12,14,355,26,h,(HMENU)1,nullptr,nullptr);CreateWindowW(L"BUTTON",L"OK",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,205,52,76,29,h,(HMENU)IDOK,nullptr,nullptr);CreateWindowW(L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,290,52,76,29,h,(HMENU)IDCANCEL,nullptr,nullptr);return 0;}if(m==WM_COMMAND){auto st=(State*)GetWindowLongPtrW(h,GWLP_USERDATA);if(LOWORD(w)==IDOK){wchar_t buf[512];GetDlgItemTextW(h,1,buf,512);*st->v=buf;st->accepted=true;DestroyWindow(h);return 0;}if(LOWORD(w)==IDCANCEL){DestroyWindow(h);return 0;}}if(m==WM_CLOSE){DestroyWindow(h);return 0;}return DefWindowProcW(h,m,w,l);};RegisterClassW(&wc);reg=true;}RECT r;GetWindowRect(win,&r);HWND dialog=CreateWindowExW(WS_EX_DLGMODALFRAME,cls,caption,WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_VISIBLE,r.left+100,r.top+100,390,125,win,nullptr,GetModuleHandleW(nullptr),&st);EnableWindow(win,FALSE);SetFocus(GetDlgItem(dialog,1));MSG msg;while(IsWindow(dialog)&&GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(dialog,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}EnableWindow(win,TRUE);SetForegroundWindow(win);return st.accepted;}
static void addFolder(){if(!ready())return;std::wstring n=L"New folder";if(!askName(L"New folder name",n))return;if(!safeName(n)){alert(L"Invalid folder name.");return;}std::error_code ec;if(!fs::create_directory(currentDir/n,ec)){alert(L"Could not create folder (already exists or invalid path).");return;}markDirty();refreshAll();}
static std::vector<fs::path> selectedPaths(){
 std::vector<fs::path> paths;
 for(int i=-1;(i=ListView_GetNextItem(list,i,LVNI_SELECTED))!=-1;){
  wchar_t name[32768]={};ListView_GetItemText(list,i,0,name,32768);
  if(*name)paths.push_back(currentDir/name);
 }
 return paths;
}
static void removeSelected(){
 auto paths=selectedPaths();if(paths.empty())return;
 size_t folders=0;for(const auto &p:paths){std::error_code ec;if(fs::is_directory(p,ec))++folders;}
 std::wstring question=L"Delete "+std::to_wstring(paths.size())+L" selected item(s) from the image workspace?";
 if(folders)question+=L"\n\n"+std::to_wstring(folders)+L" folder(s) and ALL their contents will be deleted.";
 question+=L"\n\nThe image file is not changed until you save.";
 if(MessageBoxW(win,question.c_str(),L"Confirm deletion",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return;
 size_t failed=0,removed=0;
 for(const auto &p:paths){std::error_code ec;auto count=fs::remove_all(p,ec);if(ec)++failed;else if(count)++removed;}
 if (removed) markDirty();
 refreshAll();
 if(failed)alert(L"Could not remove "+std::to_wstring(failed)+L" selected item(s).");
}
// Files/folders dropped from Windows Explorer are imported into the current folder.
// Paths are collected before Drop is released; all copies stay in the temporary workspace
// until the user explicitly saves/rebuilds the LittleFS image.
static void importDroppedFiles(HDROP drop){
 UINT count=DragQueryFileW(drop,0xFFFFFFFF,nullptr,0);
 std::vector<fs::path> inputs;
 for(UINT i=0;i<count;++i){UINT length=DragQueryFileW(drop,i,nullptr,0);std::wstring buffer(length+1,L'\0');DragQueryFileW(drop,i,buffer.data(),length+1);buffer.resize(length);inputs.emplace_back(buffer);}
 DragFinish(drop);
 if(!ready()||inputs.empty())return;
 size_t added=0,failed=0,skipped=0;
 for(const auto &src:inputs){
  std::error_code ec;
  if(!fs::exists(src,ec)){++failed;continue;}
  fs::path dst=currentDir/src.filename();
  // Don't accidentally import a folder into itself or into one of its descendants.
  auto canonicalSrc=fs::weakly_canonical(src,ec);if(ec){++failed;continue;}
  auto canonicalDst=fs::weakly_canonical(dst,ec);if(ec){++failed;continue;}
  auto a=canonicalSrc.wstring(),b=canonicalDst.wstring();
  std::transform(a.begin(),a.end(),a.begin(),towupper);
  std::transform(b.begin(),b.end(),b.begin(),towupper);
  if(a==b||(fs::is_directory(src,ec)&&b.size()>a.size()&&b.compare(0,a.size(),a)==0&&(b[a.size()]==L'\\'||b[a.size()]==L'/'))){++skipped;continue;}
  if(fs::exists(dst,ec)){
   auto msg=L"Overwrite existing "+dst.filename().wstring()+L"?\n\nFolder contents will be merged; matching files replaced.";
   if(MessageBoxW(win,msg.c_str(),L"Import dropped files",MB_YESNO|MB_ICONQUESTION)!=IDYES){++skipped;continue;}
  }
  if(fs::is_directory(src,ec)){
   fs::create_directories(dst,ec);
   if(!ec)fs::copy(src,dst,fs::copy_options::recursive|fs::copy_options::overwrite_existing,ec);
  }else if(fs::is_regular_file(src,ec)){
   fs::copy_file(src,dst,fs::copy_options::overwrite_existing,ec);
  }else {++skipped;continue;}
  if(ec)++failed;else ++added;
 }
 (void)skipped;
 if (added) markDirty();
 refreshAll();
 if(failed)alert(L"Import finished, but "+std::to_wstring(failed)+L" item(s) could not be copied.");
}
static void renameSelected(){fs::path p=selected();if(p.empty())return;std::wstring n=p.filename().wstring();if(!askName(L"Rename",n))return;if(!safeName(n)){alert(L"Invalid name.");return;}std::error_code ec;fs::rename(p,p.parent_path()/n,ec);if(ec)alert(L"Rename failed. Name may already exist.");else markDirty();refreshAll();}
static void exportSelected(){fs::path p=selected();if(p.empty())return;fs::path dst;std::error_code ec;if(fs::is_directory(p)){if(!chooseFolder(dst))return;fs::copy(p,dst/p.filename(),fs::copy_options::recursive|fs::copy_options::overwrite_existing,ec);}else{if(!chooseFile(dst,true,L"All files\0*.*\0\0"))return;fs::copy_file(p,dst,fs::copy_options::overwrite_existing,ec);}if(ec)alert(L"Export failed.");}

static LRESULT CALLBACK listDropSubclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR /*data*/){
 if(msg==WM_DROPFILES){importDroppedFiles((HDROP)w);return 0;}
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,listDropSubclass,id);
 return DefSubclassProc(h,msg,w,l);
}
void openBuilder(HWND parent);
void openFlasher(HWND parent);
static HMENU menu(){HMENU main=CreateMenu(),file=CreatePopupMenu(),edit=CreatePopupMenu(),tools=CreatePopupMenu();AppendMenuW(file,MF_STRING,ID_OPEN,L"Open image...\tCtrl+O");AppendMenuW(file,MF_STRING,ID_SAVE,L"Save image\tCtrl+S");AppendMenuW(file,MF_STRING,ID_SAVEAS,L"Save image as...");AppendMenuW(main,MF_POPUP,(UINT_PTR)file,L"File");AppendMenuW(edit,MF_STRING,ID_ADD,L"Add files... (or drag and drop)");AppendMenuW(edit,MF_STRING,ID_FOLDER,L"New folder...");AppendMenuW(edit,MF_STRING,ID_RENAME,L"Rename selected\tF2");AppendMenuW(edit,MF_STRING,ID_DELETE,L"Delete selected\tDel");AppendMenuW(edit,MF_STRING,ID_EXPORT,L"Export selected...");AppendMenuW(main,MF_POPUP,(UINT_PTR)edit,L"Edit");AppendMenuW(tools,MF_STRING,ID_REFRESH,L"Refresh view");AppendMenuW(tools,MF_SEPARATOR,0,nullptr);AppendMenuW(tools,MF_STRING,ID_TOOL,L"Firmware Builder...");AppendMenuW(tools,MF_STRING,ID_FLASH,L"Firmware Flasher...");AppendMenuW(main,MF_POPUP,(UINT_PTR)tools,L"Tools");return main;}
static void explorerPaint(HWND h){
 PAINTSTRUCT ps{}; HDC dc=BeginPaint(h,&ps); RECT r{};GetClientRect(h,&r);
 Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
 Gdiplus::SolidBrush bg(Gdiplus::Color(255,244,247,251)), white(Gdiplus::Color(255,255,255,255));
 Gdiplus::Pen border(Gdiplus::Color(255,222,230,240),1.0f);
 g.FillRectangle(&bg,0,0,r.right,r.bottom);g.FillRectangle(&white,0,0,r.right,121);
 g.DrawLine(&border,0,120,r.right,120);
 auto card=[&](int x,int y,int w,int height){if(w<=0||height<=0)return;
  Gdiplus::GraphicsPath path;Gdiplus::REAL X=(Gdiplus::REAL)x+.5f,Y=(Gdiplus::REAL)y+.5f,W=(Gdiplus::REAL)w-1,H=(Gdiplus::REAL)height-1,D=16;
  path.AddArc(X,Y,D,D,180,90);path.AddArc(X+W-D,Y,D,D,270,90);path.AddArc(X+W-D,Y+H-D,D,D,0,90);path.AddArc(X,Y+H-D,D,D,90,90);path.CloseFigure();g.FillPath(&white,&path);g.DrawPath(&border,&path);
 };
 int side=std::max(220,static_cast<int>(r.right)/4), bodyHeight=std::max(70,static_cast<int>(r.bottom)-184);
 card(18,140,side-9,bodyHeight);card(side+18,140,r.right-side-36,bodyHeight);
 SetBkMode(dc,TRANSPARENT);SelectObject(dc,explorerSmallFont);SetTextColor(dc,RGB(35,105,230));
 TextOutW(dc,28,13,L"DISPLAY TOOLKIT  /  LITTLEFS",27);
 SelectObject(dc,explorerFont);SetTextColor(dc,RGB(24,39,62));
 TextOutW(dc,28,36,L"File explorer",13);
 SelectObject(dc,explorerSmallFont);SetTextColor(dc,RGB(101,117,138));
 TextOutW(dc,28,73,L"Browse, edit and deploy LittleFS images",lstrlenW(L"Browse, edit and deploy LittleFS images"));
 SetTextColor(dc,RGB(24,39,62));TextOutW(dc,34,155,L"FOLDERS",7);TextOutW(dc,side+34,155,L"IMAGE CONTENTS",14);
 // Entire table header is GDI+ painted; the native grey header is hidden.
 int hx=side+28,hy=185,hw=std::max(100, static_cast<int>(r.right) - side - 56);
 Gdiplus::Graphics graphics(dc);graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
 Gdiplus::SolidBrush headBg(Gdiplus::Color(255,238,244,252));
 graphics.FillRectangle(&headBg,hx,hy,hw,35);
 Gdiplus::Pen sep(Gdiplus::Color(255,219,229,242),1.f);
 graphics.DrawLine(&sep,hx,hy+34,hx+hw,hy+34);
 SelectObject(dc,explorerSmallFont);SetTextColor(dc,RGB(65,84,114));SetBkMode(dc,TRANSPARENT);
 TextOutW(dc,hx+16,hy+9,L"NAME",4);
 TextOutW(dc,hx+316,hy+9,L"TYPE",4);
 TextOutW(dc,hx+406,hy+9,L"SIZE",4);
 EndPaint(h,&ps);
}
static void explorerDrawButton(DRAWITEMSTRUCT* d){
 RECT r=d->rcItem; bool primary=d->CtlID==ID_OPEN || d->CtlID==ID_SAVE;
 bool pressed=(d->itemState&ODS_SELECTED)!=0;
 COLORREF fill=primary?(pressed?RGB(27,88,201):RGB(35,105,230)):(pressed?RGB(231,239,251):RGB(250,252,255));
 Gdiplus::Graphics g(d->hDC);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
 Gdiplus::Color fc(255,GetRValue(fill),GetGValue(fill),GetBValue(fill));
 Gdiplus::GraphicsPath path;float x=r.left+.5f,y=r.top+.5f,w=float(r.right-r.left)-1,z=float(r.bottom-r.top)-1,radius=12;
 path.AddArc(x,y,radius,radius,180,90);path.AddArc(x+w-radius,y,radius,radius,270,90);path.AddArc(x+w-radius,y+z-radius,radius,radius,0,90);path.AddArc(x,y+z-radius,radius,radius,90,90);path.CloseFigure();
 Gdiplus::SolidBrush brush(fc);Gdiplus::Pen pen(primary?fc:Gdiplus::Color(255,222,230,240),1.f);g.FillPath(&brush,&path);g.DrawPath(&pen,&path);
 wchar_t txt[64]{};GetWindowTextW(d->hwndItem,txt,64);SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,primary?RGB(255,255,255):RGB(24,39,62));
 SelectObject(d->hDC,explorerSmallFont);DrawTextW(d->hDC,txt,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 if(d->itemState&ODS_FOCUS){RECT focus=r;InflateRect(&focus,-5,-5);DrawFocusRect(d->hDC,&focus);}
}
static void layout(HWND h){RECT r{};GetClientRect(h,&r);int width=r.right,height=r.bottom;int statusH=25;
 int side=std::max(220,width/4);int bodyHeight=std::max(70,height-184);
 MoveWindow(status,18,height-statusH-10,width-36,statusH,TRUE);
 MoveWindow(tree,28,188,side-30,bodyHeight-55,TRUE);
 MoveWindow(list,side+28,220,width-side-56,bodyHeight-87,TRUE);
 // Responsive toolbar: all buttons stay accessible on narrower windows.
 int widths[]={94,80,92,102,90,98,96};int total=0;for(int w:widths)total+=w+7;
 int x=width-total-16;if(x<18)x=18;
 for(int i=0;i<7;i++){if(explorerButtons[i])MoveWindow(explorerButtons[i],x,83,widths[i],34,TRUE);x+=widths[i]+7;}
 InvalidateRect(h,nullptr,FALSE);
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){switch(m){case WM_CREATE:{win=h;INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_TREEVIEW_CLASSES|ICC_LISTVIEW_CLASSES|ICC_BAR_CLASSES};InitCommonControlsEx(&ic);
 Gdiplus::GdiplusStartupInput gi;Gdiplus::GdiplusStartup(&explorerGdiToken,&gi,nullptr);
 explorerFont=CreateFontW(-28,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,FF_SWISS,L"Segoe UI");
 explorerSmallFont=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,FF_SWISS,L"Segoe UI");
 tree=CreateWindowExW(0,WC_TREEVIEWW,L"",WS_CHILD|WS_VISIBLE|TVS_HASLINES|TVS_LINESATROOT|TVS_HASBUTTONS|TVS_SHOWSELALWAYS,0,0,200,200,h,(HMENU)ID_TREE,nullptr,nullptr);
 list=CreateWindowExW(0,WC_LISTVIEWW,L"",WS_CHILD|WS_VISIBLE|LVS_REPORT|LVS_SHOWSELALWAYS|LVS_NOSORTHEADER|LVS_NOCOLUMNHEADER,0,0,500,200,h,(HMENU)ID_LIST,nullptr,nullptr);
 SendMessageW(tree,WM_SETFONT,(WPARAM)explorerSmallFont,TRUE);SendMessageW(list,WM_SETFONT,(WPARAM)explorerSmallFont,TRUE);
 TreeView_SetIndent(tree,22);TreeView_SetBkColor(tree,RGB(255,255,255));TreeView_SetTextColor(tree,RGB(24,39,62));
 ListView_SetBkColor(list,RGB(255,255,255));ListView_SetTextBkColor(list,RGB(255,255,255));ListView_SetTextColor(list,RGB(24,39,62));
 ListView_SetExtendedListViewStyle(list,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP|LVS_EX_HEADERDRAGDROP);
 rowHeightImages=ImageList_Create(1,42,ILC_COLOR32,1,1);if(rowHeightImages){ListView_SetImageList(list,rowHeightImages,LVSIL_SMALL);}
 HWND header=ListView_GetHeader(list);if(header){SendMessageW(header,WM_SETFONT,(WPARAM)explorerSmallFont,TRUE);SetWindowTheme(header,L"",L"");}
 LVCOLUMNW c{};c.mask=LVCF_TEXT|LVCF_WIDTH;c.pszText=(LPWSTR)L"Name";c.cx=300;ListView_InsertColumn(list,0,&c);c.pszText=(LPWSTR)L"Type";c.cx=90;ListView_InsertColumn(list,1,&c);c.pszText=(LPWSTR)L"Bytes";c.cx=110;ListView_InsertColumn(list,2,&c);
 if(header){for(int i=0;i<3;++i){HDITEMW hi{};hi.mask=HDI_FORMAT;if(SendMessageW(header,HDM_GETITEMW,i,(LPARAM)&hi)){hi.fmt|=HDF_OWNERDRAW;SendMessageW(header,HDM_SETITEMW,i,(LPARAM)&hi);}}}
 status=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_LEFT,0,0,0,0,h,nullptr,nullptr,nullptr);SendMessageW(status,WM_SETFONT,(WPARAM)explorerSmallFont,TRUE);
 const wchar_t*names[]={L"Open image",L"Save",L"Add files",L"New folder",L"Refresh",L"Builder",L"Flasher"};
 const int ids[]={ID_OPEN,ID_SAVE,ID_ADD,ID_FOLDER,ID_REFRESH,ID_TOOL,ID_FLASH};
 for(int i=0;i<7;i++)explorerButtons[i]=CreateWindowW(L"BUTTON",names[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,0,90,30,h,(HMENU)(INT_PTR)ids[i],nullptr,nullptr);
 // Keep commands available through right-click and shortcuts, without a classic menu bar.
 DragAcceptFiles(h,TRUE);DragAcceptFiles(list,TRUE);SetWindowSubclass(list,listDropSubclass,1,0);
 layout(h);setStatus();return 0;}
 case WM_SIZE:layout(h);return 0;
 case WM_PAINT:explorerPaint(h);return 0;
 case WM_ERASEBKGND:return TRUE;
 case WM_DRAWITEM:if(l){
  auto* di=(DRAWITEMSTRUCT*)l;
  if(di->CtlType==ODT_HEADER){
   RECT r=di->rcItem;HBRUSH b=CreateSolidBrush(RGB(246,249,253));FillRect(di->hDC,&r,b);DeleteObject(b);
   wchar_t title[128]={};HDITEMW hi{};hi.mask=HDI_TEXT;hi.pszText=title;hi.cchTextMax=128;
   SendMessageW(di->hwndItem,HDM_GETITEMW,di->itemID,(LPARAM)&hi);
   SelectObject(di->hDC,explorerSmallFont);SetBkMode(di->hDC,TRANSPARENT);SetTextColor(di->hDC,RGB(83,103,132));
   r.left+=14;r.right-=8;DrawTextW(di->hDC,title,-1,&r,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
   RECT line=di->rcItem;line.top=line.bottom-1;HBRUSH edge=CreateSolidBrush(RGB(225,232,241));FillRect(di->hDC,&line,edge);DeleteObject(edge);
   return TRUE;
  }
  explorerDrawButton(di);return TRUE;
 }break;
 case WM_CONTEXTMENU:{
  POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};if(pt.x==-1&&pt.y==-1)GetCursorPos(&pt);
  HMENU base=menu();
  HMENU context=CreatePopupMenu();
  AppendMenuW(context,MF_STRING,ID_OPEN,L"Open image...");AppendMenuW(context,MF_STRING,ID_SAVE,L"Save image");AppendMenuW(context,MF_STRING,ID_SAVEAS,L"Save as...");
  AppendMenuW(context,MF_SEPARATOR,0,nullptr);
  AppendMenuW(context,MF_STRING,ID_ADD,L"Add files...");AppendMenuW(context,MF_STRING,ID_FOLDER,L"New folder...");AppendMenuW(context,MF_STRING,ID_RENAME,L"Rename selected");AppendMenuW(context,MF_STRING,ID_DELETE,L"Delete selected");AppendMenuW(context,MF_STRING,ID_EXPORT,L"Export selected...");
  AppendMenuW(context,MF_SEPARATOR,0,nullptr);AppendMenuW(context,MF_STRING,ID_REFRESH,L"Refresh");AppendMenuW(context,MF_STRING,ID_TOOL,L"Firmware Builder");AppendMenuW(context,MF_STRING,ID_FLASH,L"Firmware Flasher");
  int cmd=TrackPopupMenu(context,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,h,nullptr);DestroyMenu(context);DestroyMenu(base);
  if (cmd) {
   SendMessageW(h, WM_COMMAND, (WPARAM)cmd, 0);
  }
  return 0;
 }
 case WM_DROPFILES:importDroppedFiles((HDROP)w);return 0;
 case WM_NOTIFY:{auto n=(NMHDR*)l;
  if(n->hwndFrom==ListView_GetHeader(list)&&n->code==NM_CUSTOMDRAW){
    auto* cd=(NMCUSTOMDRAW*)l;
    if(cd->dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
    if(cd->dwDrawStage==CDDS_ITEMPREPAINT){
      HDC dc=cd->hdc;RECT rc=cd->rc;HBRUSH brush=CreateSolidBrush(RGB(247,250,254));FillRect(dc,&rc,brush);DeleteObject(brush);
      SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(91,108,134));SelectObject(dc,explorerSmallFont);
      wchar_t label[64]={};HDITEMW item{};item.mask=HDI_TEXT;item.pszText=label;item.cchTextMax=64;SendMessageW(n->hwndFrom, HDM_GETITEMW, (WPARAM)cd->dwItemSpec, (LPARAM)&item);
      rc.left+=13;DrawTextW(dc,label,-1,&rc,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
      RECT line=cd->rc;line.top=line.bottom-1;HBRUSH edge=CreateSolidBrush(RGB(225,232,241));FillRect(dc,&line,edge);DeleteObject(edge);return CDRF_SKIPDEFAULT;
    }
  }
  if(n->hwndFrom==list&&n->code==NM_CUSTOMDRAW){
    auto* cd=(NMLVCUSTOMDRAW*)l;
    if(cd->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
    if(cd->nmcd.dwDrawStage==CDDS_ITEMPREPAINT){
      bool selected=(cd->nmcd.uItemState&CDIS_SELECTED)!=0;
      cd->clrText=selected?RGB(18,64,145):RGB(31,46,70);
      cd->clrTextBk=selected?RGB(221,236,255):((cd->nmcd.dwItemSpec%2)?RGB(247,250,254):RGB(255,255,255));
      return CDRF_NEWFONT;
    }
  }
  if(n->hwndFrom==tree&&n->code==TVN_SELCHANGEDW){HTREEITEM item=TreeView_GetSelection(tree);if(item&&!workDir.empty()){currentDir=pathFromTree(item);refreshList();}}if(n->hwndFrom==list&&n->code==NM_DBLCLK){fs::path p=selected();if(!p.empty()&&fs::is_directory(p)){currentDir=p;refreshList();}else if(!p.empty())ShellExecuteW(h,L"open",p.c_str(),nullptr,nullptr,SW_SHOWNORMAL);}return 0;}
 case WM_KEYDOWN:if(w==VK_DELETE){removeSelected();return 0;}if(w==VK_F2){renameSelected();return 0;}break;
 case WM_COMMAND:{switch(LOWORD(w)){case ID_OPEN:{fs::path p;if(chooseFile(p,false,L"LittleFS images\0*.bin;*.img\0All files\0*.*\0\0"))load(p);break;}case ID_SAVE:if(!imagePath.empty())writeImage(imagePath);else alert(L"Open an image first.");break;case ID_SAVEAS:{if(!ready())break;fs::path p;if(chooseFile(p,true,L"LittleFS images\0*.bin\0All files\0*.*\0\0",L"bin"))writeImage(p);break;}case ID_ADD:addFiles();break;case ID_FOLDER:addFolder();break;case ID_DELETE:removeSelected();break;case ID_RENAME:renameSelected();break;case ID_EXPORT:exportSelected();break;case ID_REFRESH:refreshAll();break;case ID_TOOL:openBuilder(h);break;case ID_FLASH:openFlasher(h);break;default:break;}return 0;}
 case WM_CLOSE:if(!confirmDiscard())return 0;DestroyWindow(h);return 0;
 case WM_DESTROY:{std::error_code ec;if(!workDir.empty())fs::remove_all(workDir.parent_path(),ec);if(!embeddedToolDir.empty())fs::remove_all(embeddedToolDir,ec);if(rowHeightImages)ImageList_Destroy(rowHeightImages);if(explorerFont)DeleteObject(explorerFont);if(explorerSmallFont)DeleteObject(explorerSmallFont);if(explorerGdiToken)Gdiplus::GdiplusShutdown(explorerGdiToken);PostQuitMessage(0);return 0;}}
 return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int show){CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=h;wc.lpszClassName=L"LittleFSExplorerApp";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassW(&wc);HWND wnd=CreateWindowW(wc.lpszClassName,L"Display Toolkit - LittleFS Explorer",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1150,720,nullptr,nullptr,h,nullptr);ShowWindow(wnd,show);UpdateWindow(wnd);ACCEL ac[]={{FVIRTKEY|FCONTROL,'O',ID_OPEN},{FVIRTKEY|FCONTROL,'S',ID_SAVE},{FVIRTKEY,VK_F2,ID_RENAME},{FVIRTKEY,VK_DELETE,ID_DELETE}};HACCEL acc=CreateAcceleratorTableW(ac,4);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){if(!TranslateAcceleratorW(wnd,acc,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}DestroyAcceleratorTable(acc);CoUninitialize();return (int)msg.wParam;}


// ===== Firmware build engine (formerly handle.cpp) =====
#define UNICODE
#define _UNICODE

struct BuildOptions {
 std::filesystem::path root, arduinoRoot, mingwBin;
 std::wstring target, variant, mode;
};

#include <windows.h>
#include <algorithm>
#include <fstream>
#include <vector>
namespace fs=std::filesystem;
namespace {
std::wstring buildQuote(const std::wstring&s){std::wstring r=L"\"";int n=0;for(auto c:s){if(c==L'\\'){n++;continue;}if(c==L'"'){r.append(n*2+1,L'\\');r+=c;n=0;continue;}r.append(n,L'\\');n=0;r+=c;}r.append(n*2,L'\\');return r+L"\"";}
std::wstring ini(const fs::path&p,const wchar_t *key,const wchar_t *def){wchar_t b[8192]={};GetPrivateProfileStringW(L"Build",key,def,b,8192,p.c_str());return b;}
bool isfile(const fs::path&p){return fs::is_regular_file(p);}
fs::path firstExisting(const std::vector<fs::path>& candidates){for(auto&p:candidates)if(isfile(p))return p;return {};}
fs::path locateCli(const BuildOptions &o,const fs::path& cfg){auto custom=ini(cfg,L"ArduinoCli",L"");fs::path c=custom;if(!custom.empty()&&isfile(c))return c;
 return firstExisting({o.arduinoRoot/L"resources/app/lib/backend/resources/arduino-cli.exe",o.arduinoRoot/L"App/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe",o.arduinoRoot/L"App/arduino-ide/resources/app/lib/backend/resources/arduino-cli.exe",o.arduinoRoot/L"App/ArduinoIDE/resources/app/lib/backend/resources/arduino-cli.exe"});}
struct Board {std::wstring prefix,defs;int flashMB;bool s3,allowLittlefs;};
Board boardFor(const std::wstring&t){
 if(t==L"CYD_ILI9341")return {L"esp32-2432S028R-ILI9341",L"-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0",4,false,false};
 if(t==L"CYD_ILI9341_V2")return {L"esp32-2432S028R-ILI9341-V2",L"-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=1",4,false,false};
 if(t==L"CYD_ST7789")return {L"esp32-2432S028R-ST7789",L"-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=2",4,false,false};
 struct Entry{const wchar_t*name;int backend;int flash;bool lfs;};
 static const Entry e[]={ {L"EC8048S070B",5,4,false},{L"EC8048S070C",4,16,true},{L"EC8048S070CT",6,16,true},{L"JC3248W535C",1,16,true},{L"WS8048S043C",2,16,true},{L"WS8048S070C",3,16,true},{L"CYD8048S070C",8,16,true},{L"WSTOUCHLCD28",7,16,true}};
 for(auto &v:e)if(t==v.name)return {std::wstring(L"esp32s3-")+v.name,L"-DDISPLAY_BACKEND="+std::to_wstring(v.backend),v.flash,true,v.lfs};
 return {};
}
bool usesLittleFS(const Board& board,const std::wstring& variant){
 return board.allowLittlefs && (variant==L"native" || variant==L"littlefs");
}
bool hasLittleFSPartition(const fs::path& path){
 // Fourth entry of partitions_littlefs.csv, including the spiffs label.
 const unsigned char expected[]={0xaa,0x50,1,0x82,0,0,0x79,0,0,0,0x86,0,'s','p','i','f','f','s',0};
 unsigned char entry[sizeof expected];
 std::ifstream table(path,std::ios::binary);
 return table.seekg(3*32).read(reinterpret_cast<char*>(entry),sizeof entry)
     && std::equal(entry,entry+sizeof entry,expected);
}
std::wstring fqbn(const Board&b,const std::wstring&v,const fs::path& cfg){
 bool small=(v==L"factory8mb"||v==L"ota8mb");int mb=small?8:b.flashMB;
 const wchar_t* defaultS3=L"esp32:esp32:esp32s3:PartitionScheme=custom,FlashSize=16M,FlashMode=qio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default";
 if(b.prefix==L"esp32s3-CYD8048S070C"){
  auto value=ini(cfg,small?L"Esp32S3_8MFqbn":L"Esp32S3_16MFqbn",defaultS3);
  auto pos=value.find(L"CDCOnBoot=cdc");
  if(pos!=std::wstring::npos)value.replace(pos,13,L"CDCOnBoot=default");
  if(small && (pos=value.find(L"FlashSize=16M"))!=std::wstring::npos)value.replace(pos,13,L"FlashSize=8M");
  return value;
 }
 if(!b.s3)return ini(cfg,L"Esp32Fqbn",L"esp32:esp32:esp32:PartitionScheme=custom,FlashSize=4M");
 if(mb==4)return ini(cfg,L"Esp32S3_4MFqbn",L"esp32:esp32:esp32s3:PartitionScheme=custom,FlashSize=4M,FlashMode=qio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default");
 if(mb==8)return ini(cfg,L"Esp32S3_8MFqbn",L"esp32:esp32:esp32s3:PartitionScheme=custom,FlashSize=8M,FlashMode=qio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default");
 return ini(cfg,L"Esp32S3_16MFqbn",defaultS3);
}
std::wstring flags(const fs::path&cfg,const Board&b,const std::wstring&variant){
 bool full=(b.flashMB==16||variant==L"factory"||variant==L"factory8mb"||variant==L"factory16mb"||variant==L"ota8mb"||variant==L"ota16mb"||variant==L"littlefs");
 auto define=[&](const wchar_t*key,const wchar_t*def,const wchar_t*name){return L" -D"+std::wstring(name)+L"="+ini(cfg,key,def);};
 std::wstring f=define(L"EnablePiStarTouchSsh",L"1",L"ENABLE_PISTAR_TOUCH_SSH")+L" -DMMDVM_DEFAULT_DESKTOP_ONLY=0";
 f+=L" -DMMDVM_CYD_OTA_SQUEEZE="+std::wstring(full?L"0":ini(cfg,L"CydOtaSqueeze",L"1"));
 f+=L" -DCORE_DEBUG_LEVEL=0"+define(L"NetworkStackBytes",L"14336",L"MMDVM_CYD_NETWORK_STACK_BYTES")+define(L"EarlyWeatherHttpTest",L"1",L"MMDVM_CYD_EARLY_WEATHER_HTTP_TEST")+define(L"NetworkOnLoop",L"1",L"MMDVM_CYD_NETWORK_ON_LOOP")+define(L"ScreenMirror",L"1",L"MMDVM_CYD_SCREEN_MIRROR_TEST_ENABLED")+define(L"TrafficEnabled",L"0",L"MMDVM_CYD_TRAFFIC_ENABLED");
 if(full)f+=L" -DFILE_MANAGER_ENABLE_ZIP=1 -DENABLE_TARGET_LIST_SD_LOOKUP=1"+define(L"TargetListAutoDownload",L"0",L"ENABLE_TARGET_LIST_AUTO_DOWNLOAD")+L" -DCONFIG_JSON_DOC_CAPACITY=32768";
 else if(ini(cfg,L"CydOtaSqueeze",L"1")==L"1")f+=L" -DFILE_MANAGER_ENABLE_ZIP=0 -DENABLE_TARGET_LIST_SD_LOOKUP=1"+define(L"TargetListAutoDownload",L"0",L"ENABLE_TARGET_LIST_AUTO_DOWNLOAD")+L" -DCONFIG_JSON_DOC_CAPACITY=24576";
 f+=L" "+b.defs;if(usesLittleFS(b,variant))f+=L" -DMMDVM_USE_LITTLEFS=1";return f;
}
std::string csvFor(const std::wstring&v,const Board&b){
 if(usesLittleFS(b,v))return {};
 if(v==L"ota8mb")return "# Name,Type,SubType,Offset,Size,Flags\nnvs,data,nvs,0x9000,0x5000,\notadata,data,ota,0xe000,0x2000,\napp0,app,ota_0,0x10000,0x3E0000,\napp1,app,ota_1,0x3F0000,0x3E0000,\nspiffs,data,spiffs,0x7D0000,0x30000,\n";
 if(v==L"factory8mb")return "# Name,Type,SubType,Offset,Size,Flags\nnvs,data,nvs,0x9000,0x5000,\notadata,data,ota,0xe000,0x2000,\nfactory,app,factory,0x10000,0x7C0000,\nspiffs,data,spiffs,0x7D0000,0x30000,\n";
 if(v==L"factory16mb")return "# Name,Type,SubType,Offset,Size,Flags\nnvs,data,nvs,0x9000,0x5000,\notadata,data,ota,0xe000,0x2000,\nfactory,app,factory,0x10000,0xF00000,\nspiffs,data,spiffs,0xF10000,0xF0000,\n";
 if(v==L"ota16mb")return "# Name,Type,SubType,Offset,Size,Flags\nnvs,data,nvs,0x9000,0x5000,\notadata,data,ota,0xe000,0x2000,\napp0,app,ota_0,0x10000,0x780000,\napp1,app,ota_1,0x790000,0x780000,\nspiffs,data,spiffs,0xF10000,0xF0000,\n";
 if(v==L"factory")return "# Name,Type,SubType,Offset,Size,Flags\nnvs,data,nvs,0x9000,0x5000,\notadata,data,ota,0xe000,0x2000,\nfactory,app,factory,0x10000,0x3E0000,\nspiffs,data,spiffs,0x3F0000,0x10000,\n";
 return "# Name,Type,SubType,Offset,Size,Flags\nnvs,data,nvs,0x9000,0x5000,\notadata,data,ota,0xe000,0x2000,\napp0,app,ota_0,0x10000,0x1F0000,\napp1,app,ota_1,0x200000,0x1F0000,\nspiffs,data,spiffs,0x3F0000,0x10000,\n";
}
bool run(const fs::path&exe,const std::vector<std::wstring>&args,const fs::path&cwd,DWORD &exitCode){
 std::wstring cmd=buildQuote(exe.wstring());for(auto&s:args)cmd+=L" "+buildQuote(s);std::vector<wchar_t> buf(cmd.begin(),cmd.end());buf.push_back(0);
 STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
 BOOL ok=CreateProcessW(exe.c_str(),buf.data(),nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,nullptr,cwd.c_str(),&si,&pi);
 if(!ok){exitCode=GetLastError();return false;}WaitForSingleObject(pi.hProcess,INFINITE);GetExitCodeProcess(pi.hProcess,&exitCode);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return true;
}
fs::path findArtifact(const fs::path&a,const fs::path&b,const std::vector<std::wstring>&names){for(auto&name:names){auto p=firstExisting({a/name,b/name});if(!p.empty())return p;}return {};}
bool copyArtifact(const fs::path&a,const fs::path&b,const fs::path&dest,const std::vector<std::wstring>&names,bool required){auto p=findArtifact(a,b,names);if(p.empty())return !required;fs::copy_file(p,dest,fs::copy_options::overwrite_existing);return true;}
}
bool nativeBuild(const BuildOptions&o,std::wstring&error){
 try{
 const fs::path cfg=o.root/L"display-toolkit.ini";auto cli=locateCli(o,cfg);
 if(cli.empty()){error=L"arduino-cli.exe was not found. Set [Build] ArduinoCli in display-toolkit.ini, or configure the Arduino IDE root.";return false;}
 fs::path source=o.root/L"mmdvm-display";if(!isfile(source/L"mmdvm-display.ino"))source=o.root;
 if(!isfile(source/L"mmdvm-display.ino")){error=L"Cannot find mmdvm-display.ino. Select a project folder containing the sketch or an mmdvm-display subfolder.";return false;}
 Board board=boardFor(o.target);if(board.prefix.empty()){error=L"Unsupported display target.";return false;}
 std::vector<std::wstring> variants;
 if(o.mode==L"Firmware + desktop"){error=L"Desktop companion build is not configured. Choose a firmware build mode; no batch-file fallback is used.";return false;}
 if(o.mode==L"LittleFS firmware")variants={L"littlefs"};
 else if(o.mode==L"All variants")variants=board.flashMB==16?std::vector<std::wstring>{L"factory8mb",L"ota8mb",L"factory16mb",L"ota16mb"}:std::vector<std::wstring>{L"factory",L"ota"};
 else variants={o.variant==L"native"?L"native":o.variant};
 if(o.mode==L"All variants"&&board.allowLittlefs)variants.push_back(L"littlefs");
 for(auto&v:variants){
  if(v==L"littlefs"&&!board.allowLittlefs){error=L"This display does not support LittleFS builds in the original configuration.";return false;}
  if((v==L"ota16mb"||v==L"factory16mb"||v==L"ota8mb"||v==L"factory8mb")&&board.flashMB!=16){error=L"The selected firmware variant does not match this board's flash capacity.";return false;}
 }
 fs::path work=o.root/L"_display_toolkit_work", stage=work/L"stage/mmdvm-display", firmware=o.root/L"firmware";
 if(fs::exists(work)){error=L"Working directory already exists: "+work.wstring()+L". Remove it after checking that no previous build is in progress.";return false;}
 fs::create_directories(stage);fs::create_directories(firmware);
 for(const auto& entry:fs::directory_iterator(source)){
  const auto file=entry.path();if(file==work||file.filename()==L"_display_toolkit_work"||file.filename()==L"firmware")continue;
  auto dest=stage/file.filename();
  if(entry.is_directory())fs::copy(file,dest,fs::copy_options::recursive|fs::copy_options::overwrite_existing);
  else if(entry.is_regular_file())fs::copy_file(file,dest,fs::copy_options::overwrite_existing);
 }
 for(auto&v:variants){
  std::wstring output=board.prefix+(v==L"native"?L"":L"-"+v);
  fs::path partition=stage/L"partitions.csv";
  if(usesLittleFS(board,v)){
   fs::path custom=o.root/L"partitions_littlefs.csv";if(!isfile(custom)){error=L"Missing partitions_littlefs.csv in the project root. This is required for the LittleFS layout.";return false;}
   fs::copy_file(custom,partition,fs::copy_options::overwrite_existing);
  }else if(v==L"ota"&&isfile(o.root/L"partitions_ota.csv"))fs::copy_file(o.root/L"partitions_ota.csv",partition,fs::copy_options::overwrite_existing);
  else if(v==L"factory"&&isfile(o.root/L"partitions_huge.csv"))fs::copy_file(o.root/L"partitions_huge.csv",partition,fs::copy_options::overwrite_existing);
  else {auto csv=csvFor(v,board);std::ofstream out(partition,std::ios::binary|std::ios::trunc);out<<csv;}
  auto build=work/L"arduino-builds"/output,outdir=work/L"arduino-output"/output;fs::create_directories(build);fs::create_directories(outdir);
  std::wstring defs=flags(cfg,board,v);
  std::vector<std::wstring> args={L"compile",L"--export-binaries",L"--fqbn",fqbn(board,v,cfg),L"--build-path",build.wstring(),L"--output-dir",outdir.wstring(),L"--build-property",L"compiler.cpp.extra_flags="+defs,L"--build-property",L"compiler.c.extra_flags="+defs};
  auto libs=ini(cfg,L"ExtraLibraries",L"");if(!libs.empty()){args.push_back(L"--libraries");args.push_back(libs);}
  args.push_back(stage.wstring());DWORD code=1;
  if(!run(cli,args,o.root,code)){error=L"Unable to launch arduino-cli.exe (Windows error "+std::to_wstring(code)+L").";return false;}
  if(code){error=L"Arduino CLI compilation failed for "+output+L" (exit code "+std::to_wstring(code)+L"). See the compiler console.";return false;}
  std::wstring name=L"mmdvm-display";
  auto copy=[&](const std::wstring&suffix,const std::vector<std::wstring>&names,bool required){return copyArtifact(outdir,build,firmware/(output+suffix),names,required);};
  if(!copy(L".bin",{name+L".ino.bin",name+L".bin"},true)||!copy(L".bootloader.bin",{name+L".ino.bootloader.bin",name+L".bootloader.bin",L"bootloader.bin"},true)||!copy(L".partitions.bin",{name+L".ino.partitions.bin",name+L".partitions.bin",L"partitions.bin"},true)){error=L"Build completed but required binary artifacts are missing for "+output;return false;}
  if(!copy(L".boot.bin",{name+L".ino.boot_app0.bin",name+L".boot_app0.bin",L"boot_app0.bin"},false)){} // optional on boards with different boot layout
  uintmax_t maxApp=2031616;
  if(v==L"factory")maxApp=4063232;
  else if(v==L"ota8mb")maxApp=4063232;
  else if(v==L"factory8mb")maxApp=8126464;
  else if(v==L"factory16mb")maxApp=15728640;
  else if(v==L"ota16mb"||v==L"littlefs"||(v==L"native"&&board.flashMB==16))maxApp=7864320;
  const auto appFile=firmware/(output+L".bin");
  if(fs::file_size(appFile)>maxApp){error=L"Firmware is too large for the selected partition mode: "+appFile.wstring();return false;}
  if(usesLittleFS(board,v)){
   fs::path img=o.root/L"littlefs-ota16mb_8048.bin";auto c=ini(cfg,L"LittleFsImage",L"");if(!c.empty())img=c;
   if(!isfile(img)){error=L"LittleFS image missing: "+img.wstring();return false;}
   if(fs::file_size(img)!=0x860000){error=L"LittleFS image must be 8781824 bytes.";return false;}
   if(!hasLittleFSPartition(firmware/(output+L".partitions.bin"))){error=L"Expected LittleFS at 0x790000.";return false;}
   fs::copy_file(img,firmware/(output+L".filesystem.bin"),fs::copy_options::overwrite_existing);
  }
 }
 fs::remove_all(work);return true;
 }catch(const fs::filesystem_error&e){error=L"Filesystem error: "+fs::path(e.path1()).wstring()+L" (check permissions, file locks and free disk space).";return false;}
 catch(const std::exception&){error=L"Unexpected build error. The _display_toolkit_work directory has been kept for inspection.";return false;}
}


// ===== Firmware flasher and builder (formerly toolkit.cpp) =====
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <gdiplus.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <windowsx.h>
#include <shlobj.h>
#include <filesystem>
#include <string>
#include <vector>
#include <fstream>


namespace toolkit_ui {

struct WindowState { HWND hwnd=nullptr; bool flashing=false; HWND projectEdit=nullptr,arduinoEdit=nullptr,mingwEdit=nullptr,targetCombo=nullptr,variantCombo=nullptr,portCombo=nullptr,modeCombo=nullptr,baudEdit=nullptr,eraseCheck=nullptr; };
static HWND builderWindow=nullptr, flasherWindow=nullptr;
static WindowState* current=nullptr;
static fs::path configFile;
static ULONG_PTR gdiplusToken=0;
static HFONT uiFont=nullptr, headingFont=nullptr, smallFont=nullptr, heroFont=nullptr;
static constexpr COLORREF BG=RGB(244,247,251), CARD=RGB(255,255,255), INK=RGB(24,39,62), MUTED=RGB(101,117,138), ACCENT=RGB(35,105,230), BORDER=RGB(222,230,240);
static HFONT makeFont(int pixels,int weight){return CreateFontW(-pixels,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");}
static void initFonts(){if(uiFont)return;Gdiplus::GdiplusStartupInput in;Gdiplus::GdiplusStartup(&gdiplusToken,&in,nullptr);uiFont=makeFont(17,FW_NORMAL);headingFont=makeFont(18,FW_SEMIBOLD);smallFont=makeFont(14,FW_NORMAL);heroFont=makeFont(29,FW_BOLD);}
static Gdiplus::Color gc(COLORREF c, BYTE alpha=255){return Gdiplus::Color(alpha,GetRValue(c),GetGValue(c),GetBValue(c));}
static void rounded(HDC dc,RECT r,COLORREF fill,COLORREF border,int radius){
 Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
 Gdiplus::GraphicsPath path;float x=(float)r.left+.5f,y=(float)r.top+.5f,w=(float)(r.right-r.left)-1,h=(float)(r.bottom-r.top)-1;
 float d=(float)radius;if(d>w)d=w;if(d>h)d=h;
 path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);path.CloseFigure();
 Gdiplus::SolidBrush brush(gc(fill));Gdiplus::Pen pen(gc(border),1.f);g.FillPath(&brush,&path);g.DrawPath(&pen,&path);
}
static void printText(HDC dc,const wchar_t* t,int x,int y,HFONT font,COLORREF color){
 SelectObject(dc,font);SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);TextOutW(dc,x,y,t,lstrlenW(t));
}
static void paintInterface(HWND h,bool flashing){
 PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT client;GetClientRect(h,&client);
 {Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
 Gdiplus::SolidBrush bg(gc(BG)),white(gc(CARD)),light(gc(BORDER));
 g.FillRectangle(&bg,0,0,client.right,client.bottom);g.FillRectangle(&white,0,0,client.right,108);g.FillRectangle(&light,0,107,client.right,1);}
 rounded(dc,RECT{23,124,857,flashing?237:338},CARD,BORDER,18);
 rounded(dc,RECT{23,flashing?251:351,857,flashing?450:560},CARD,BORDER,18);
 if(flashing)rounded(dc,RECT{23,464,857,611},CARD,BORDER,18);
 printText(dc,flashing?L"DEVICE DEPLOYMENT":L"FIRMWARE WORKSPACE",34,15,smallFont,ACCENT);
 printText(dc,flashing?L"Flash firmware":L"Build firmware",33,37,heroFont,INK);
 printText(dc,flashing?L"Select a device, choose the firmware, then deploy.":L"Configure your workspace and compile firmware images.",35,80,smallFont,MUTED);
 if(flashing){
  printText(dc,L"01  PROJECT LOCATION",43,139,headingFont,INK);
  printText(dc,L"Folder containing your firmware images",43,166,smallFont,MUTED);
  printText(dc,L"02  FIRMWARE IMAGE",43,267,headingFont,INK);
  printText(dc,L"Select the display target and image variant",43,295,smallFont,MUTED);
  printText(dc,L"Display target",43,330,smallFont,MUTED);printText(dc,L"Firmware variant",438,330,smallFont,MUTED);
  printText(dc,L"03  DEVICE CONNECTION",43,480,headingFont,INK);
  printText(dc,L"Serial port",43,520,smallFont,MUTED);printText(dc,L"Baud rate",459,520,smallFont,MUTED);
 }else{
  printText(dc,L"01  WORKSPACE & TOOLCHAIN",43,139,headingFont,INK);
  printText(dc,L"Set the project path and your local build tools",43,166,smallFont,MUTED);
  printText(dc,L"02  BUILD CONFIGURATION",43,367,headingFont,INK);
  printText(dc,L"Choose the device and firmware outputs",43,395,smallFont,MUTED);
  printText(dc,L"Display target",43,420,smallFont,MUTED);printText(dc,L"Firmware variant",438,420,smallFont,MUTED);
  printText(dc,L"Build mode",43,491,smallFont,MUTED);
 }
 printText(dc,flashing?L"Review firmware and COM port before flashing.":L"Output files are written to the firmware folder.",35,638,smallFont,MUTED);
 EndPaint(h,&ps);
}
static void drawButton(DRAWITEMSTRUCT* d){
 RECT r=d->rcItem;bool primary=d->CtlID==304||d->CtlID==305;bool pressed=(d->itemState&ODS_SELECTED)!=0;
 COLORREF fill=primary?(pressed?RGB(23,84,195):ACCENT):(pressed?RGB(231,238,249):RGB(246,249,253));
 rounded(d->hDC,r,fill,primary?fill:BORDER,12);
 wchar_t txt[128]{};GetWindowTextW(d->hwndItem,txt,128);
 SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,primary?RGB(255,255,255):INK);
 SelectObject(d->hDC,uiFont);DrawTextW(d->hDC,txt,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 if(d->itemState&ODS_FOCUS){RECT focus=r;InflateRect(&focus,-5,-5);DrawFocusRect(d->hDC,&focus);}
}
static LRESULT CALLBACK fieldSubclass(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
 if(m==WM_SETFOCUS||m==WM_KILLFOCUS){LRESULT result=DefSubclassProc(h,m,w,l);HWND parent=GetParent(h);if(parent)InvalidateRect(parent,nullptr,FALSE);return result;}
 if(m==WM_NCDESTROY)RemoveWindowSubclass(h,fieldSubclass,id);
 return DefSubclassProc(h,m,w,l);
}
static void drawCombo(DRAWITEMSTRUCT* d){
 if(!d || !d->hDC) return;
 const bool inField=(d->itemState & ODS_COMBOBOXEDIT)!=0;
 const bool selected=!inField && (d->itemState & ODS_SELECTED)!=0;
 RECT r=d->rcItem;
 HDC dc=d->hDC;
 COLORREF bg=selected?RGB(228,238,253):RGB(255,255,255);
 HBRUSH b=CreateSolidBrush(bg);FillRect(dc,&r,b);DeleteObject(b);
 int index=(d->itemID==(UINT)-1)?(int)SendMessageW(d->hwndItem,CB_GETCURSEL,0,0):(int)d->itemID;
 wchar_t value[512]={};
 if(index>=0)SendMessageW(d->hwndItem,CB_GETLBTEXT,(WPARAM)index,(LPARAM)value);
 RECT textRect=r;textRect.left+=13;textRect.right-=14;
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,selected?RGB(24,84,180):INK);
 HFONT old=(HFONT)SelectObject(dc,uiFont);
 DrawTextW(dc,value,-1,&textRect,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
 SelectObject(dc,old);
 if(selected && (d->itemState&ODS_FOCUS)){RECT fr=r;InflateRect(&fr,-3,-2);DrawFocusRect(dc,&fr);}
}
// Draw the closed combo face ourselves, including border, text and chevron.
// The expanded list retains keyboard navigation and scrolling from Win32.
static LRESULT CALLBACK comboFaceSubclass(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
 if(m==WM_PAINT){
   LRESULT result=DefSubclassProc(h,m,w,l);
   HDC dc=GetDC(h);if(dc){RECT rc{};GetClientRect(h,&rc);
     HBRUSH bg=CreateSolidBrush(CARD);FillRect(dc,&rc,bg);DeleteObject(bg);
     RECT shape{1,1,rc.right-1,rc.bottom-1};rounded(dc,shape,CARD,GetFocus()==h?ACCENT:BORDER,10);
     RECT arrow{rc.right-37,2,rc.right-2,rc.bottom-2};rounded(dc,arrow,RGB(243,247,253),BORDER,9);
     HPEN pen=CreatePen(PS_SOLID,2,RGB(83,103,135));HGDIOBJ old=SelectObject(dc,pen);
     int ax=rc.right-20,ay=rc.bottom/2;MoveToEx(dc,ax-5,ay-2,nullptr);LineTo(dc,ax,ay+3);LineTo(dc,ax+5,ay-2);
     SelectObject(dc,old);DeleteObject(pen);
     int selection=(int)SendMessageW(h,CB_GETCURSEL,0,0);wchar_t label[512]={};
     if(selection>=0)SendMessageW(h,CB_GETLBTEXT,selection,(LPARAM)label);
     RECT t{14,0,rc.right-43,rc.bottom};SetBkMode(dc,TRANSPARENT);SetTextColor(dc,INK);
     HFONT previous=(HFONT)SelectObject(dc,uiFont);DrawTextW(dc,label,-1,&t,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
     SelectObject(dc,previous);ReleaseDC(h,dc);
   }return result;
 }
 if(m==WM_SETFOCUS||m==WM_KILLFOCUS){LRESULT result=DefSubclassProc(h,m,w,l);InvalidateRect(h,nullptr,TRUE);return result;}
 if(m==WM_NCDESTROY)RemoveWindowSubclass(h,comboFaceSubclass,id);
 return DefSubclassProc(h,m,w,l);
}
static void fontChildren(HWND h){EnumChildWindows(h,[](HWND child,LPARAM)->BOOL{SendMessageW(child,WM_SETFONT,(WPARAM)uiFont,TRUE);return TRUE;},0);}

#define panel (current->hwnd)
#define projectEdit (current->projectEdit)
#define arduinoEdit (current->arduinoEdit)
#define mingwEdit (current->mingwEdit)
#define targetCombo (current->targetCombo)
#define variantCombo (current->variantCombo)
#define portCombo (current->portCombo)
#define modeCombo (current->modeCombo)
#define baudEdit (current->baudEdit)
#define eraseCheck (current->eraseCheck)
static const wchar_t* targets[]={L"CYD_ILI9341",L"CYD_ST7789",L"CYD_ILI9341_V2",L"EC8048S070B",L"EC8048S070C",L"EC8048S070CT",L"JC3248W535C",L"WS8048S043C",L"WS8048S070C",L"CYD8048S070C",L"WSTOUCHLCD28"};
static const wchar_t* variants[]={L"native",L"factory",L"ota",L"factory8mb",L"ota8mb",L"factory16mb",L"ota16mb",L"littlefs"};
static const wchar_t* modes[]={L"Firmware only",L"LittleFS firmware",L"All variants",L"Firmware + desktop"};
static std::wstring field(HWND h){int n=GetWindowTextLengthW(h);std::wstring s(n+1,L'\0');GetWindowTextW(h,s.data(),n+1);s.resize(n);return s;}
static std::wstring pick(HWND h){int n=(int)SendMessageW(h,CB_GETCURSEL,0,0);if(n<0)return {};wchar_t buf[256]={};SendMessageW(h,CB_GETLBTEXT,n,(LPARAM)buf);return buf;}
static std::wstring ini(const wchar_t*k,const wchar_t*defaultValue){wchar_t s[32768];GetPrivateProfileStringW(L"Toolkit",k,defaultValue,s,32768,configFile.c_str());return s;}
static void save(){
 auto put=[&](const wchar_t*k,const std::wstring&v){WritePrivateProfileStringW(L"Toolkit",k,v.c_str(),configFile.c_str());};
 put(L"ProjectRoot",field(projectEdit));put(L"Target",pick(targetCombo));put(L"Variant",pick(variantCombo));
 if(!current->flashing){put(L"ArduinoRoot",field(arduinoEdit));put(L"MingwBin",field(mingwEdit));put(L"Mode",pick(modeCombo));}
 else{put(L"Port",field(portCombo));put(L"Baud",field(baudEdit));put(L"SkipErase",SendMessageW(eraseCheck,BM_GETCHECK,0,0)==BST_CHECKED?L"1":L"0");}
}
static HWND control(HWND h,const wchar_t*cls,const wchar_t*label,DWORD style,int x,int y,int w,int ht,int id=0){return CreateWindowExW(0,cls,label,WS_CHILD|WS_VISIBLE|style,x,y,w,ht,h,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);}
static void chooseCombo(HWND h,const std::wstring&s){int n=(int)SendMessageW(h,CB_GETCOUNT,0,0);for(int i=0;i<n;i++){wchar_t buf[256]={};SendMessageW(h,CB_GETLBTEXT,i,(LPARAM)buf);if(s==buf){SendMessageW(h,CB_SETCURSEL,i,0);return;}}SendMessageW(h,CB_SETCURSEL,0,0);}
static void browseFolder(HWND edit){
 BROWSEINFOW bi{};bi.hwndOwner=panel;bi.lpszTitle=L"Choose a folder";bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
 PIDLIST_ABSOLUTE pid=SHBrowseForFolderW(&bi);if(!pid)return;
 wchar_t path[MAX_PATH]={};if(SHGetPathFromIDListW(pid,path)){SetWindowTextW(edit,path);save();}
 CoTaskMemFree(pid);
}
static void refreshPorts(){std::wstring old=field(portCombo);SendMessageW(portCombo,CB_RESETCONTENT,0,0);for(int i=1;i<=256;i++){std::wstring port=L"COM"+std::to_wstring(i);wchar_t target[1024];if(QueryDosDeviceW(port.c_str(),target,1024))SendMessageW(portCombo,CB_ADDSTRING,0,(LPARAM)port.c_str());}chooseCombo(portCombo,old);}
static bool extract(int id,const fs::path &out){HRSRC r=FindResourceW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(id),RT_RCDATA);if(!r)return false;HGLOBAL d=LoadResource(GetModuleHandleW(nullptr),r);DWORD sz=SizeofResource(GetModuleHandleW(nullptr),r);void* p=LockResource(d);if(!p||!sz)return false;HANDLE f=CreateFileW(out.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f==INVALID_HANDLE_VALUE)return false;DWORD written=0;BOOL ok=WriteFile(f,p,sz,&written,nullptr);CloseHandle(f);return ok&&written==sz;}
static void message(const std::wstring&s,UINT kind=MB_ICONERROR){MessageBoxW(panel,s.c_str(),L"Display Toolkit",MB_OK|kind);}
static std::wstring quoted(const std::wstring& value){
 std::wstring out=L"\"";unsigned slashes=0;
 for(wchar_t ch:value){if(ch==L'\\'){++slashes;continue;}if(ch==L'"'){out.append(slashes*2+1,L'\\');out+=ch;slashes=0;continue;}out.append(slashes,L'\\');slashes=0;out+=ch;}
 out.append(slashes*2,L'\\');return out+L"\"";
}
static std::wstring prefixFor(const std::wstring& target){
 if(target==L"CYD_ST7789")return L"esp32-2432S028R-ST7789";
 if(target==L"CYD_ILI9341")return L"esp32-2432S028R-ILI9341";
 if(target==L"CYD_ILI9341_V2")return L"esp32-2432S028R-ILI9341-V2";
 if(target==L"CYD_ILI9341_V2")return L"esp32-2432S028R-ILI9341-V2";
 if(target==L"JC3248W535C"||target==L"WS8048S043C"||target==L"WS8048S070C"||target==L"CYD8048S070C"||target==L"EC8048S070C"||target==L"EC8048S070B"||target==L"EC8048S070CT"||target==L"WSTOUCHLCD28")return L"esp32s3-"+target;
 return {};
}
static bool flashDirect(const fs::path& root){
 const std::wstring target=pick(targetCombo),variant=pick(variantCombo),port=field(portCombo),baud=field(baudEdit);
 if(port.size()<4||port.substr(0,3)!=L"COM"||port.find_first_not_of(L"0123456789",3)!=std::wstring::npos){message(L"Enter a valid COM port (for example COM5).");return false;}
 if(baud.empty()||baud.find_first_not_of(L"0123456789")!=std::wstring::npos){message(L"Flash baud must be numeric.");return false;}
 std::wstring prefix=prefixFor(target);if(prefix.empty()){message(L"Unknown display target.");return false;}
 bool isS3=prefix.rfind(L"esp32s3-",0)==0;
 const auto board=boardFor(target);
 bool littlefs=usesLittleFS(board,variant);
 if(variant==L"littlefs"&&!littlefs){message(L"LittleFS requires a 16 MB target.");return false;}
 if(variant!=L"native")prefix+=L"-"+variant;
 fs::path firmware=root/L"firmware";
 std::vector<std::pair<std::wstring,fs::path>> segments;
 auto add=[&](const wchar_t*addr,const std::wstring& suffix,bool required=true)->bool{
   fs::path file=firmware/(prefix+suffix);if(!fs::is_regular_file(file)){if(required){message(L"Firmware file missing:\n"+file.wstring());return false;}return true;}
   segments.emplace_back(addr,file);return true;
 };
 if(!add(isS3?L"0x0000":L"0x1000",L".bootloader.bin"))return false;
 if(!add(L"0x8000",L".partitions.bin"))return false;
 if(!add(L"0xe000",L".boot.bin",false))return false;
 if(!add(L"0x10000",L".bin"))return false;
 if(littlefs){
   if(!add(L"0x790000",L".filesystem.bin"))return false;
   std::error_code ec;
   if(fs::file_size(segments.back().second,ec)!=0x860000 || !hasLittleFSPartition(firmware/(prefix+L".partitions.bin"))){
     message(L"LittleFS image size or partition table mismatch. Rebuild before flashing.");return false;
   }
 }
 fs::path executable=root/L"esptool.exe";
 if(!fs::is_regular_file(executable)){
   if(!extract(104,executable)){message(L"esptool.exe not found. Copy it into the project folder, or place it beside the Makefile and rebuild to embed it.");return false;}
 }
 bool erase=SendMessageW(eraseCheck,BM_GETCHECK,0,0)!=BST_CHECKED;
 std::wstring plan=L"Device: "+target+L"\nVariant: "+variant+L"\nPort: "+port+L"\nBaud: "+baud+L"\nChip: "+(isS3?L"esp32s3":L"esp32")+L"\nFull erase: "+(erase?L"YES":L"NO")+L"\n\nImages:\n";
 for(auto& [address,file]:segments)plan+=address+L"  "+file.filename().wstring()+L"\n";
 plan+=L"\nFlash this connected device?";
 if(MessageBoxW(panel,plan.c_str(),L"Confirm flash operation",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return false;
 // Use the executable directly: no .bat or cmd.exe. Separate process for erase and write for safe sequencing.
 // Execute in a dedicated worker console by generating a temporary launch helper is intentionally avoided.
 std::wstring args=L"--chip "+std::wstring(isS3?L"esp32s3":L"esp32")+L" --port "+port;
 // For an optional full erase, run esptool synchronously before initiating write-flash.
 auto run=[&](const std::wstring& command,bool wait)->bool{
   std::wstring cmd=quoted(executable.wstring())+L" "+command;std::vector<wchar_t> buffer(cmd.begin(),cmd.end());buffer.push_back(0);
   STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
   BOOL ok=CreateProcessW(executable.c_str(),buffer.data(),nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,nullptr,root.c_str(),&si,&pi);
   if(!ok){message(L"Failed to start esptool.exe (Windows error "+std::to_wstring(GetLastError())+L").");return false;}
   if(wait){WaitForSingleObject(pi.hProcess,INFINITE);DWORD code=1;GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);if(code!=0){message(L"esptool erase failed, exit code "+std::to_wstring(code));return false;}}
   else{CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}return true;
 };
 if(erase&&!run(args+L" erase-flash",true))return false;
 std::wstring command=args+L" --baud "+baud+L" write-flash -z";
 for(const auto& [address,file]:segments)command+=L" "+address+L" "+quoted(file.wstring());
 return run(command,false);
}
static bool start(bool flashing){
 save();fs::path root=field(projectEdit);
 if(root.empty()||!fs::is_directory(root)){message(L"Choose the MMDVM-Display project content folder first.");return false;}
 if(flashing)return flashDirect(root);
 BuildOptions options{root,fs::path(field(arduinoEdit)),fs::path(field(mingwEdit)),pick(targetCombo),pick(variantCombo),pick(modeCombo)};
 std::wstring error;
 if(!nativeBuild(options,error)){message(L"Build failed:\n"+error);return false;}
 message(L"Firmware build completed. Files saved in the firmware folder.",MB_ICONINFORMATION);
 return true;
}
static LRESULT CALLBACK windowProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCCREATE){auto cs=(CREATESTRUCTW*)l;auto state=(WindowState*)cs->lpCreateParams;state->hwnd=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)state);}
 auto state=(WindowState*)GetWindowLongPtrW(h,GWLP_USERDATA);
 if(!state)return DefWindowProcW(h,m,w,l);
 current=state;
 if(m==WM_CREATE){
   initFonts();
   if(configFile.empty()){wchar_t p[32768];GetModuleFileNameW(nullptr,p,32768);configFile=fs::path(p).parent_path()/L"display-toolkit.ini";}
   // All controls sit within painted cards. Keep IDs and handlers stable.
   projectEdit=control(h,L"EDIT",ini(L"ProjectRoot",L"").c_str(),ES_AUTOHSCROLL|WS_TABSTOP,46,193,648,29);
   control(h,L"BUTTON",L"Browse",BS_OWNERDRAW|WS_TABSTOP,710,190,125,34,401);
   if(!state->flashing){
     arduinoEdit=control(h,L"EDIT",ini(L"ArduinoRoot",L"C:\\ArduinoIDE").c_str(),ES_AUTOHSCROLL|WS_TABSTOP,46,241,648,29);
     control(h,L"BUTTON",L"Browse",BS_OWNERDRAW|WS_TABSTOP,710,238,125,34,402);
     mingwEdit=control(h,L"EDIT",ini(L"MingwBin",L"C:\\w64devkit\\bin").c_str(),ES_AUTOHSCROLL|WS_TABSTOP,46,289,648,29);
     control(h,L"BUTTON",L"Browse",BS_OWNERDRAW|WS_TABSTOP,710,286,125,34,403);
   }
   int y=state->flashing?353:444;
   targetCombo=control(h,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_VSCROLL|WS_TABSTOP,46,y,376,260);
   for(auto t:targets)SendMessageW(targetCombo,CB_ADDSTRING,0,(LPARAM)t);
   chooseCombo(targetCombo,ini(L"Target",L"WS8048S070C"));
   variantCombo=control(h,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_VSCROLL|WS_TABSTOP,440,y,395,260);
   for(auto t:variants)SendMessageW(variantCombo,CB_ADDSTRING,0,(LPARAM)t);
   chooseCombo(variantCombo,ini(L"Variant",L"littlefs"));
   if(!state->flashing){
     modeCombo=control(h,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_VSCROLL|WS_TABSTOP,46,515,789,180);
     for(auto t:modes)SendMessageW(modeCombo,CB_ADDSTRING,0,(LPARAM)t);
     chooseCombo(modeCombo,ini(L"Mode",L"Firmware only"));
     control(h,L"BUTTON",L"Save settings",BS_OWNERDRAW|WS_TABSTOP,560,622,130,40,303);
     control(h,L"BUTTON",L"Build firmware  >",BS_OWNERDRAW|WS_TABSTOP,700,622,155,40,304);
   }else{
     portCombo=control(h,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_VSCROLL|WS_TABSTOP,46,543,247,230);
     refreshPorts();chooseCombo(portCombo,ini(L"Port",L"COM5"));
     control(h,L"BUTTON",L"Refresh ports",BS_OWNERDRAW|WS_TABSTOP,307,541,134,34,302);
     baudEdit=control(h,L"EDIT",ini(L"Baud",L"460800").c_str(),ES_AUTOHSCROLL|WS_TABSTOP,462,543,165,29);
     eraseCheck=control(h,L"BUTTON",L"Skip full-chip erase (keep device data)",BS_OWNERDRAW|WS_TABSTOP,46,578,420,32,306);
     SendMessageW(eraseCheck,BM_SETCHECK,ini(L"SkipErase",L"0")==L"1"?BST_CHECKED:BST_UNCHECKED,0);
     control(h,L"BUTTON",L"Save settings",BS_OWNERDRAW|WS_TABSTOP,560,622,130,40,303);
     control(h,L"BUTTON",L"Flash device  >",BS_OWNERDRAW|WS_TABSTOP,700,622,155,40,305);
   }
   fontChildren(h);
   for(HWND cb:{targetCombo,variantCombo,modeCombo,portCombo})if(cb){SendMessageW(cb,CB_SETITEMHEIGHT,(WPARAM)-1,33);SendMessageW(cb,CB_SETITEMHEIGHT,(WPARAM)0,36);SetWindowSubclass(cb,comboFaceSubclass,1,0);}
   SendMessageW(projectEdit,EM_SETCUEBANNER,TRUE,(LPARAM)L"Select the firmware project folder...");
   for(HWND e:{projectEdit,arduinoEdit,mingwEdit,baudEdit})if(e)SetWindowSubclass(e,fieldSubclass,1,0);
   return 0;
 }
 if(m==WM_PAINT){paintInterface(h,state->flashing);return 0;}
 if(m==WM_DRAWITEM){auto d=(DRAWITEMSTRUCT*)l;
   if(d->CtlType==ODT_COMBOBOX)drawCombo(d);
   else if(d->CtlID==306 && d->hwndItem==eraseCheck){
     RECT rr=d->rcItem;HDC dc=d->hDC;HBRUSH b=CreateSolidBrush(BG);FillRect(dc,&rr,b);DeleteObject(b);
     RECT sq{rr.left+2,rr.top+7,rr.left+20,rr.top+25};
     rounded(dc,sq,SendMessageW(eraseCheck,BM_GETCHECK,0,0)==BST_CHECKED?ACCENT:CARD,BORDER,6);
     if(SendMessageW(eraseCheck,BM_GETCHECK,0,0)==BST_CHECKED){
       HPEN pen=CreatePen(PS_SOLID,2,RGB(255,255,255));HGDIOBJ old=SelectObject(dc,pen);
       MoveToEx(dc,sq.left+4,sq.top+9,nullptr);LineTo(dc,sq.left+8,sq.top+13);LineTo(dc,sq.left+15,sq.top+5);
       SelectObject(dc,old);DeleteObject(pen);
     }
     RECT text=rr;text.left+=30;SetBkMode(dc,TRANSPARENT);SetTextColor(dc,INK);
     SelectObject(dc,uiFont);DrawTextW(dc,L"Skip full-chip erase (keep device data)",-1,&text,DT_VCENTER|DT_SINGLELINE);
   }else drawButton(d);return TRUE;}
 if(m==WM_MEASUREITEM){auto mi=(MEASUREITEMSTRUCT*)l;if(mi->CtlType==ODT_COMBOBOX){mi->itemHeight=38;return TRUE;}}
 if(m==WM_ERASEBKGND)return TRUE;
 if(m==WM_CTLCOLORSTATIC){HDC dc=(HDC)w;SetBkMode(dc,TRANSPARENT);SetTextColor(dc,INK);return (LRESULT)GetStockObject(NULL_BRUSH);}
 if(m==WM_CTLCOLOREDIT || m==WM_CTLCOLORLISTBOX){HDC dc=(HDC)w;SetBkColor(dc,CARD);SetTextColor(dc,INK);return (LRESULT)GetStockObject(WHITE_BRUSH);}
 if(m==WM_COMMAND){switch(LOWORD(w)){
   case 401:browseFolder(projectEdit);return 0;
   case 402:if(arduinoEdit)browseFolder(arduinoEdit);return 0;
   case 403:if(mingwEdit)browseFolder(mingwEdit);return 0;
   case 302:refreshPorts();return 0;
   case 306:SendMessageW(eraseCheck,BM_SETCHECK,SendMessageW(eraseCheck,BM_GETCHECK,0,0)==BST_CHECKED?BST_UNCHECKED:BST_CHECKED,0);InvalidateRect(eraseCheck,nullptr,TRUE);return 0;
   case 303:save();message(L"Settings saved.",MB_ICONINFORMATION);return 0;
   case 304:start(false);return 0;
   case 305:start(true);return 0;
 }}
 if(m==WM_CLOSE){save();DestroyWindow(h);return 0;}
 if(m==WM_NCDESTROY){if(state->flashing)flasherWindow=nullptr;else builderWindow=nullptr;SetWindowLongPtrW(h,GWLP_USERDATA,0);delete state;current=nullptr;return DefWindowProcW(h,m,w,l);}
 return DefWindowProcW(h,m,w,l);
}
static void openWindow(HWND parent,bool flashing){
 HWND& existing=flashing?flasherWindow:builderWindow;
 if(existing){SetForegroundWindow(existing);return;}
 static bool registered=false;
 if(!registered){WNDCLASSW wc{};wc.lpfnWndProc=windowProc;wc.hInstance=GetModuleHandleW(nullptr);wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);wc.lpszClassName=L"DisplayToolkitWorkerWindow";RegisterClassW(&wc);registered=true;}
 auto state=new WindowState{};state->flashing=flashing;
 existing=CreateWindowW(L"DisplayToolkitWorkerWindow",flashing?L"Display Toolkit - Firmware Flasher":L"Display Toolkit - Firmware Builder",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,880,720,parent,nullptr,GetModuleHandleW(nullptr),state);
 if(!existing){delete state;return;}ShowWindow(existing,SW_SHOW);UpdateWindow(existing);
}
} // namespace toolkit_ui
void openBuilder(HWND parent){toolkit_ui::openWindow(parent,false);}
void openFlasher(HWND parent){toolkit_ui::openWindow(parent,true);}
void openToolkit(HWND parent){openBuilder(parent);}
