#ifndef ARDOUR_UI_VST3_BRIDGE_H
#define ARDOUR_UI_VST3_BRIDGE_H

// C boundary in front of libardour's VST3PluginModule and VST3PI.
// This header stays free of Steinberg and BeAPI types. The bridge
// does not open a Session, write a scan cache, or call set_owner.

struct Vst3Class {
	char	name[64];
	char	uid[40];
	char	path[512];
	int		instrument;
};

struct Vst3Plug;

#ifdef __cplusplus
extern "C" {
#endif

// Classes whose category is an audio effect. uid is the 32-char FUID.
int			vst3_scan(const char* dir, Vst3Class* out, int max);

// path is the .so. uid is the class id from vst3_scan. error may be NULL.
Vst3Plug*	vst3_open(const char* path, const char* uid, char* error, int errorCap);
void		vst3_close(Vst3Plug* plug);

int			vst3_param_count(Vst3Plug* plug);
void		vst3_param_name(Vst3Plug* plug, int index, char* dest, int cap);
float		vst3_param_get(Vst3Plug* plug, int index);
void		vst3_param_set(Vst3Plug* plug, int index, float norm);

// frames is at most 256. mono is copied to every input; NULL is silence.
// interleaved receives stereo when non-NULL. Returns the peak.
float		vst3_render(Vst3Plug* plug, float* interleaved, int frames,
				const float* mono);

// In place. chans[0..nch) are planar track channels. frames is at most 256.
// Returns the peak. Does not allocate and does not play a tone.
float		vst3_process_planar(Vst3Plug* plug, float** chans, int nch,
				int frames);

int			vst3_has_editor(Vst3Plug* plug);
// Preferred editor size in pixels. 0 when the plug-in has no view yet.
int			vst3_editor_size(Vst3Plug* plug, int* width, int* height);
// window is the X11 window from kanso_plugin_editor_open.
int			vst3_attach(Vst3Plug* plug, unsigned long window);
// Is the editor a native view? Then it goes in a BView, not an X window.
int			vst3_wants_view(Vst3Plug* plug);
// view must be in a window, and the caller holds that window's lock. The same
// goes for vst3_detach later.
int			vst3_attach_view(Vst3Plug* plug, void* view);
void		vst3_detach(Vst3Plug* plug);

// Runs glib's default context so a plug-in's IRunLoop timers fire.
void		vst3_idle(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
#include <memory>
namespace ARDOUR {
	class Plugin;
	class PluginInfo;
}
// Editor of a processor that is already in the graph. Detach removes
// the view and leaves the processor running. NULL when it is not a
// VST3, or when the view will not embed.
struct Vst3Live;
Vst3Live*	vst3_live_attach(const std::shared_ptr<ARDOUR::Plugin>& plugin,
				unsigned long window);
void		vst3_live_detach(Vst3Live* live);
// The same pair as above for a processor in the graph.
int			vst3_live_wants_view(const std::shared_ptr<ARDOUR::Plugin>& plugin,
				int* width, int* height);
Vst3Live*	vst3_live_attach_view(const std::shared_ptr<ARDOUR::Plugin>& plugin,
				void* view);
// What the processor reports, such as meters, for the view to show.
void		vst3_live_refresh(Vst3Live* live);

// Ask an attached view to take the size, or the nearest one it can have, which
// comes back. 0 when the view has only one size.
int			vst3_resize_view(Vst3Plug* plug, int* width, int* height);
int			vst3_live_resize_view(Vst3Live* live, int* width, int* height);
// Ardour's plugin list does not see the VST3 folders.
// This builds a PluginInfo load() can use from the module we already scanned.
// NULL when the path is not an ELF module or the uid is not 32 characters.
std::shared_ptr<ARDOUR::PluginInfo>
		vst3_plugin_info(const char* name, const char* path, const char* uid);
#endif

#endif
