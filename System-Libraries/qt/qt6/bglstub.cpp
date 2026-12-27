/*
 * libbglstub.so: the four BGLView functions the Qt platform plug-in
 * (libqhaiku.so) refers to and that no system library of Kanso OS 2026.4
 * defines. Without them the plug-in does not load. They do nothing, so Qt
 * draws with its raster engine.
 */
#include <Rect.h>
#include <SupportDefs.h>

class BGLView {
public:
	BGLView(BRect frame, const char* name, ulong resizingMode, ulong mode,
		ulong options);
	void LockGL();
	void UnlockGL();
	void* GetGLProcAddress(const char* procName);
};

BGLView::BGLView(BRect, const char*, ulong, ulong, ulong) {}
void BGLView::LockGL() {}
void BGLView::UnlockGL() {}
void* BGLView::GetGLProcAddress(const char*) { return nullptr; }
