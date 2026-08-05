/***************************************************************************

 NListCrashTest - Minimal test to reproduce NList.mcc ConstructHook_String
 crash on AROS x86_64

 Creates an NListview with an NList using MUIV_NList_ConstructHook_String,
 inserts a string entry, and runs the event loop.

***************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <dos/dos.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <libraries/mui.h>
#include <intuition/intuition.h>
#include <intuition/classusr.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/muimaster.h>
#include <proto/utility.h>
#include <proto/intuition.h>

#if !defined(__amigaos4__)
#include <clib/alib_protos.h>
#endif

struct Library *MUIMasterBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;
struct UtilityBase *UtilityBase = NULL;

#include <mui/NListview_mcc.h>

static APTR app, win, nlist, nlv;

static void fail(const char *str)
{
  if (app) MUI_DisposeObject(app);
  if (MUIMasterBase) CloseLibrary(MUIMasterBase);
  if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
  if (UtilityBase) CloseLibrary((struct Library *)UtilityBase);
  if (str) { printf("FAIL: %s\n", str); exit(20); }
  exit(0);
}

static void init(void)
{
  app = NULL;
  if((UtilityBase = (APTR)OpenLibrary("utility.library", 36)) &&
     (IntuitionBase = (APTR)OpenLibrary("intuition.library", 36)) &&
     (MUIMasterBase = OpenLibrary("muimaster.library", 19)))
  {
    /* success */
  }
  else
    fail("Failed to open libraries");
}

int main(void)
{
  LONG sigs = 0;
  LONG id;

  static const char * const usedClasses[] = {
    "NList.mcc", "NListview.mcc", NULL
  };

  init();

  app = ApplicationObject,
    MUIA_Application_Title,       "NListCrashTest",
    MUIA_Application_Version,     "$VER: NListCrashTest 1.0",
    MUIA_Application_Description, "NList construct hook crash test",
    MUIA_Application_Base,        "NListCrashTest",
    MUIA_Application_UsedClasses, usedClasses,

    SubWindow, win = WindowObject,
      MUIA_Window_Title, "NList Crash Test",
      MUIA_Window_ID,    MAKE_ID('C','R','S','H'),
      WindowContents, VGroup,
        Child, nlv = NListviewObject,
          MUIA_NListview_NList, nlist = NListObject,
            MUIA_NList_ConstructHook, MUIV_NList_ConstructHook_String,
            MUIA_NList_DestructHook,  MUIV_NList_DestructHook_String,
          End,
        End,
      End,
    End,
  End;

  if(!app) fail("Failed to create application");

  DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
    app, 5, MUIM_Application_PushMethod,
    app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);

  DoMethod(app, MUIM_Application_Load, MUIV_Application_Load_ENVARC);
  set(win, MUIA_Window_Open, TRUE);

  printf("Window opened, inserting string into NList...\n");

  /* This is the insert that triggers the crash */
  DoMethod(nlist, MUIM_NList_InsertSingle, "Hello NList!", MUIV_NList_Insert_Bottom);
  printf("Insert succeeded.\n");

  while ((id = DoMethod(app, MUIM_Application_NewInput, &sigs)) != MUIV_Application_ReturnID_Quit)
  {
    if (sigs)
    {
      sigs = Wait(sigs | SIGBREAKF_CTRL_C);
      if (sigs & SIGBREAKF_CTRL_C) break;
    }
  }

  set(win, MUIA_Window_Open, FALSE);
  DoMethod(app, MUIM_Application_Save, MUIV_Application_Save_ENVARC);
  fail(NULL);
  return 0;
}
