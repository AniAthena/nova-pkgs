/* Prints where this image loaded, its header as loaded, the ASLR policy and
   whether the token is an AppContainer's, then without an argument starts
   two copies of itself, which print the same, so the bases can be compared. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

typedef BOOL (WINAPI *policy_fn) (HANDLE, int, PVOID, SIZE_T);
typedef BOOL (WINAPI *open_token_fn) (HANDLE, DWORD, PHANDLE);
typedef BOOL (WINAPI *token_info_fn) (HANDLE, int, LPVOID, DWORD, PDWORD);

int
main (int argc, char **argv)
{
  unsigned char *base = (unsigned char *) GetModuleHandleA (0);
  IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *) base;
  IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *) (base + dos->e_lfanew);
  DWORD flags = 0, container = 0, got = 0;
  HANDLE token;
  policy_fn get_policy;
  open_token_fn open_token;
  token_info_fn token_info;
  HMODULE advapi;
  char self[MAX_PATH], command[MAX_PATH + 16];
  int i;

  get_policy = (policy_fn) GetProcAddress (GetModuleHandleA ("kernel32.dll"),
					   "GetProcessMitigationPolicy");
  if (get_policy)
    get_policy (GetCurrentProcess (), 1, &flags, sizeof flags);
  advapi = LoadLibraryA ("advapi32.dll");
  open_token = (open_token_fn) GetProcAddress (advapi, "OpenProcessToken");
  token_info = (token_info_fn) GetProcAddress (advapi, "GetTokenInformation");
  if (open_token && token_info && open_token (GetCurrentProcess (), TOKEN_QUERY, &token))
    token_info (token, 29, &container, sizeof container, &got);
  printf ("%s: base %p chars %04x dllchars %04x relocdir %lu aslr-policy %lx appcontainer %lu\n",
	  argc > 1 ? argv[1] : "parent", (void *) base,
	  (unsigned) nt->FileHeader.Characteristics,
	  (unsigned) nt->OptionalHeader.DllCharacteristics,
	  (unsigned long) nt->OptionalHeader.DataDirectory[5].Size,
	  (unsigned long) flags, (unsigned long) container);
  fflush (stdout);
  if (argc > 1)
    return 0;
  GetModuleFileNameA (0, self, sizeof self);
  for (i = 0; i < 2; i++)
    {
      STARTUPINFOA si;
      PROCESS_INFORMATION pi;
      DWORD code = 0;
      memset (&si, 0, sizeof si);
      si.cb = sizeof si;
      sprintf (command, "\"%s\" child%d", self, i);
      if (!CreateProcessA (self, command, 0, 0, TRUE, 0, 0, 0, &si, &pi))
	{
	  printf ("child%d: CreateProcess failed: %lu\n", i, (unsigned long) GetLastError ());
	  continue;
	}
      WaitForSingleObject (pi.hProcess, INFINITE);
      GetExitCodeProcess (pi.hProcess, &code);
      printf ("child%d: exit %lx\n", i, (unsigned long) code);
      fflush (stdout);
    }
  return 0;
}
