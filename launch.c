/* launch info FILE...           print each PE file's header fields
   launch cleanup                delete the experiment's AppContainer profile
   launch MODE PROGRAM ARGS...   run PROGRAM, MODE being plain, container,
                                 reloc or container+reloc */
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <userenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROFILE L"nova-exp"

static void
info (const char *path)
{
  static unsigned char buf[4096];
  FILE *f = fopen (path, "rb");
  size_t n;
  DWORD pe;
  unsigned short machine, chars, magic, dllchars;
  unsigned long long imagebase;
  unsigned long relocsize;
  unsigned char *opt;

  if (!f)
    {
      printf ("%s: cannot open\n", path);
      return;
    }
  n = fread (buf, 1, sizeof buf, f);
  fclose (f);
  (void) n;
  pe = *(DWORD *) (buf + 0x3c);
  machine = *(unsigned short *) (buf + pe + 4);
  chars = *(unsigned short *) (buf + pe + 22);
  opt = buf + pe + 24;
  magic = *(unsigned short *) opt;
  if (magic == 0x20b)
    {
      imagebase = *(unsigned long long *) (opt + 24);
      dllchars = *(unsigned short *) (opt + 70);
      relocsize = *(DWORD *) (opt + 112 + 5 * 8 + 4);
    }
  else
    {
      imagebase = *(DWORD *) (opt + 28);
      dllchars = *(unsigned short *) (opt + 70);
      relocsize = *(DWORD *) (opt + 96 + 5 * 8 + 4);
    }
  printf ("%s: machine %04x chars %04x (relocs %s) dllchars %04x (dynamicbase %s) imagebase %llx relocdir %lu\n",
	  path, machine, chars, chars & 1 ? "stripped" : "kept", dllchars,
	  dllchars & 0x40 ? "yes" : "no", imagebase, relocsize);
}

int
main (int argc, char **argv)
{
  const char *mode;
  char command[32768];
  STARTUPINFOEXA si;
  PROCESS_INFORMATION pi;
  SIZE_T size = 0;
  SECURITY_CAPABILITIES caps;
  PSID sid = 0;
  DWORD64 policy;
  DWORD code = 0;
  int i, attrs = 0;
  HRESULT hr;

  if (argc >= 2 && strcmp (argv[1], "info") == 0)
    {
      for (i = 2; i < argc; i++)
	info (argv[i]);
      return 0;
    }
  if (argc >= 2 && strcmp (argv[1], "cleanup") == 0)
    {
      printf ("delete profile: %lx\n", (unsigned long) DeleteAppContainerProfile (PROFILE));
      return 0;
    }
  if (argc < 3)
    return 2;
  mode = argv[1];
  command[0] = 0;
  for (i = 2; i < argc; i++)
    {
      strcat (command, "\"");
      strcat (command, argv[i]);
      strcat (command, i + 1 < argc ? "\" " : "\"");
    }

  memset (&si, 0, sizeof si);
  si.StartupInfo.cb = sizeof si;
  si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  si.StartupInfo.hStdInput = GetStdHandle (STD_INPUT_HANDLE);
  si.StartupInfo.hStdOutput = GetStdHandle (STD_OUTPUT_HANDLE);
  si.StartupInfo.hStdError = GetStdHandle (STD_ERROR_HANDLE);
  InitializeProcThreadAttributeList (0, 2, 0, &size);
  si.lpAttributeList = malloc (size);
  InitializeProcThreadAttributeList (si.lpAttributeList, 2, 0, &size);

  if (strstr (mode, "container"))
    {
      hr = CreateAppContainerProfile (PROFILE, PROFILE, PROFILE, 0, 0, &sid);
      if (FAILED (hr))
	hr = DeriveAppContainerSidFromAppContainerName (PROFILE, &sid);
      if (FAILED (hr))
	{
	  printf ("launch: no AppContainer SID: %lx\n", (unsigned long) hr);
	  return 3;
	}
      memset (&caps, 0, sizeof caps);
      caps.AppContainerSid = sid;
      if (!UpdateProcThreadAttribute (si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES,
				      &caps, sizeof caps, 0, 0))
	printf ("launch: capabilities attribute: %lu\n", (unsigned long) GetLastError ());
      attrs++;
    }
  if (strstr (mode, "reloc"))
    {
      policy = PROCESS_CREATION_MITIGATION_POLICY_FORCE_RELOCATE_IMAGES_ALWAYS_ON_REQ_RELOCS;
      if (!UpdateProcThreadAttribute (si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY,
				      &policy, sizeof policy, 0, 0))
	printf ("launch: mitigation attribute: %lu\n", (unsigned long) GetLastError ());
      attrs++;
    }
  fflush (stdout);
  if (!CreateProcessA (0, command, 0, 0, TRUE, attrs ? EXTENDED_STARTUPINFO_PRESENT : 0, 0, 0,
		       &si.StartupInfo, &pi))
    {
      printf ("launch %s: CreateProcess failed: %lu\n", mode, (unsigned long) GetLastError ());
      return 4;
    }
  WaitForSingleObject (pi.hProcess, INFINITE);
  GetExitCodeProcess (pi.hProcess, &code);
  printf ("launch %s: exit %lx\n", mode, (unsigned long) code);
  return 0;
}
