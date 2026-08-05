/***************************************************************************

 NListCrashTest2 - Tests YAM-style ULONG _tags[] cast to struct TagItem*
 on AROS x86_64. Uses the same DoSuperNew approach as YAM's extrasrc.h.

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

static const char * const usedClasses[] = {
  "NList.mcc", "NListview.mcc", NULL
};

static APTR app, win, nlist;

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
  }
  else
    fail("Failed to open libraries");
}

/* YAM-style: create an NList object via DoSuperNew with ULONG[] tag array */
static Object *CreateNListYAMStyle(void)
{
  Object *obj;
  struct MUI_CustomClass *cl;

  /* Get the NList class */
  cl = (struct MUI_CustomClass *)MUI_GetClass((STRPTR)"NList.mcc");
  if (!cl) return NULL;

  /* YAM's DoSuperNew: ULONG _tags[] cast to struct TagItem*
   * This is the exact pattern that causes the issue on AROS x86_64 */
  {
    ULONG _tags[] = {
      MUIA_NList_ConstructHook, (ULONG)MUIV_NList_ConstructHook_String,
      MUIA_NList_DestructHook,  (ULONG)MUIV_NList_DestructHook_String,
      TAG_DONE, 0
    };
    obj = (Object *)DoSuperMethod((Class *)cl, NULL, OM_NEW, (struct TagItem *)_tags, NULL);
  }

  return obj;
}

/* Standard MUI-style: use NListObject macro */
static Object *CreateNListMuiStyle(void)
{
  return NListObject,
    MUIA_NList_ConstructHook, MUIV_NList_ConstructHook_String,
    MUIA_NList_DestructHook,  MUIV_NList_DestructHook_String,
  End;
}

int main(void)
{
  LONG sigs = 0;
  LONG id;

  init();

  /* Test 1: MUI-style NList creation (standard macros) */
  printf("=== Test 1: MUI-style NList (standard macros) ===\n");
  app = ApplicationObject,
    MUIA_Application_Title,       "NListCrashTest2",
    MUIA_Application_Version,     "$VER: NListCrashTest2 1.0",
    MUIA_Application_Description, "NList construct hook YAM-style test",
    MUIA_Application_Base,        "NListCrashTest2",
    MUIA_Application_UsedClasses, usedClasses,

    SubWindow, win = WindowObject,
      MUIA_Window_Title, "NList Crash Test 2",
      MUIA_Window_ID,    MAKE_ID('C','R','2',' '),
      WindowContents, VGroup,
        Child, NListviewObject,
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

  printf("Window opened, inserting string via MUI-style NList...\n");
  DoMethod(nlist, MUIM_NList_InsertSingle, "Hello from MUI-style!", MUIV_NList_Insert_Bottom);
  printf("MUI-style insert succeeded.\n");

  /* Test 2: YAM-style creation */
  printf("\n=== Test 2: YAM-style NList (ULONG[] cast) ===\n");
  {
    Object *nlist2 = CreateNListYAMStyle();
    if (!nlist2)
    {
      printf("Failed to create YAM-style NList.\n");
    }
    else
    {
      printf("YAM-style NList created. Inserting string...\n");
      DoMethod(nlist2, MUIM_NList_InsertSingle, "Hello from YAM-style!", MUIV_NList_Insert_Bottom);
      printf("YAM-style insert succeeded.\n");
      MUI_DisposeObject(nlist2);
    }
  }

  /* Run event loop */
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
