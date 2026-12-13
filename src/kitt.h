/* KITT voice modulator, a Zune Area subclass embedded in the application.
   PROVISIONAL: tag values sit in a private range and are not allocated;
   names, units and IDs may change until the ABI is validated (roadmap K1). */
#ifndef KITT_H
#define KITT_H

#include <exec/types.h>
#include <libraries/mui.h>

#define KITT_TAGBASE (TAG_USER | 0x0B170000UL)

#define MUIA_Kitt_Level      (KITT_TAGBASE + 1)  /* ISG ULONG 0..65535 normalized amplitude */
#define MUIA_Kitt_Color      (KITT_TAGBASE + 2)  /* ISG ULONG 0xRRGGBB */
#define MUIA_Kitt_Segments   (KITT_TAGBASE + 3)  /* ISG ULONG per column, 3..63; odd when mirrored */
#define MUIA_Kitt_SideRatio  (KITT_TAGBASE + 4)  /* ISG ULONG side excursion, percent of centre */
#define MUIA_Kitt_Gradient   (KITT_TAGBASE + 5)  /* ISG ULONG percent of a segment, 0 = binary */
#define MUIA_Kitt_Spacing    (KITT_TAGBASE + 6)  /* ISG ULONG percent of the pitch, 0..80 */
#define MUIA_Kitt_ColumnGap  (KITT_TAGBASE + 7)  /* ISG ULONG percent of a column, 0..200 */
#define MUIA_Kitt_Unlit      (KITT_TAGBASE + 8)  /* ISG ULONG percent of the colour, 0..100 */
#define MUIA_Kitt_Mirror     (KITT_TAGBASE + 9)  /* ISG BOOL */
#define MUIA_Kitt_Redraws    (KITT_TAGBASE + 10) /* ..G ULONG segments drawn so far (diagnostic) */

#define MUIM_Kitt_Reset      (KITT_TAGBASE + 0x100) /* level 0, display dark at once */

struct MUI_CustomClass *Kitt_CreateClass(void);
void Kitt_DeleteClass(struct MUI_CustomClass *mcc);

#define KittObject(mcc) NewObject((mcc)->mcc_Class, NULL

#endif
