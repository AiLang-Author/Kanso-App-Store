# WonderBrush 2.1.2 (Haiku maintenance line).
# Sources: https://github.com/stippi/WonderBrush-v2
#   e18a764e4e292eb8eb65452c1d7597da4fa41681
# The Jamfile is the source list. A directory glob would also compile the
# experimental tools, the column-tree view, and the RSA key dump, which
# jam does not build.
# liblayout 1.4.1 headers (diversys/liblayout 1f9119e, header guards
# prefixed the way HaikuPorts does). Kanso and the Haiku tree have no
# source for it, and the upstream .so is Haiku ABI. The classes
# WonderBrush links are implemented under third_party/liblayout/src.

set(_wb_root "${CMAKE_CURRENT_SOURCE_DIR}")

set(_wb_app_dirs
	WonderBrush/src
	WonderBrush/src/canvas
	WonderBrush/src/canvas_view_states
	WonderBrush/src/gui
	WonderBrush/src/gui/listviews
	WonderBrush/src/gui/panels
	WonderBrush/src/gui/panels/about
	WonderBrush/src/gui/panels/brush_panel
	WonderBrush/src/gui/panels/color_picker
	WonderBrush/src/history
	WonderBrush/src/history/canvas_actions
	WonderBrush/src/history/container_actions
	WonderBrush/src/history/layer_actions
	WonderBrush/src/import_export
	WonderBrush/src/import_export/svg
	WonderBrush/src/language
	WonderBrush/src/minilzo
	WonderBrush/src/properties
	WonderBrush/src/properties/specific_properties
	WonderBrush/src/settings
	WonderBrush/src/support
	WonderBrush/src/tools
	WonderBrush/src/tools/brush
	WonderBrush/src/tools/crop
	WonderBrush/src/tools/crop/history
	WonderBrush/src/tools/edit_gradient
	WonderBrush/src/tools/edit_gradient/history
	WonderBrush/src/tools/auto_shape
	WonderBrush/src/tools/auto_shape/history
	WonderBrush/src/tools/filters
	WonderBrush/src/tools/font
	WonderBrush/src/tools/font/history
	WonderBrush/src/tools/mask_renderer
	WonderBrush/src/tools/select
	WonderBrush/src/tools/select/history
	WonderBrush/src/tools/shape
	WonderBrush/src/tools/shape/history
	WonderBrush/src/tools/transform
	WonderBrush/src/tools/transform/history
)

set(_wb_common_dirs
	common/src/debug
	common/src/gui
	common/src/gui/columnlistview
	common/src/gui/dimensions_control
	common/src/gui/popup_control
	common/src/gui/scrollview
	common/src/support
)

set(_wb_agg
	third_party/agg/font_freetype/agg_font_freetype.cpp
	third_party/agg/src/agg_arc.cpp
	third_party/agg/src/agg_arrowhead.cpp
	third_party/agg/src/agg_bezier_arc.cpp
	third_party/agg/src/agg_bspline.cpp
	third_party/agg/src/agg_curves.cpp
	third_party/agg/src/agg_embedded_raster_fonts.cpp
	third_party/agg/src/agg_gsv_text.cpp
	third_party/agg/src/agg_image_filters.cpp
	third_party/agg/src/agg_line_aa_basics.cpp
	third_party/agg/src/agg_line_profile_aa.cpp
	third_party/agg/src/agg_path_storage.cpp
	third_party/agg/src/agg_rasterizer_scanline_aa.cpp
	third_party/agg/src/agg_rounded_rect.cpp
	third_party/agg/src/agg_sqrt_tables.cpp
	third_party/agg/src/agg_trans_affine.cpp
	third_party/agg/src/agg_trans_double_path.cpp
	third_party/agg/src/agg_trans_perspective.cpp
	third_party/agg/src/agg_trans_single_path.cpp
	third_party/agg/src/agg_trans_warp_magnifier.cpp
	third_party/agg/src/agg_vcgen_bspline.cpp
	third_party/agg/src/agg_vcgen_contour.cpp
	third_party/agg/src/agg_vcgen_dash.cpp
	third_party/agg/src/agg_vcgen_markers_term.cpp
	third_party/agg/src/agg_vcgen_smooth_poly1.cpp
	third_party/agg/src/agg_vcgen_stroke.cpp
	third_party/agg/src/agg_vpgen_clip_polygon.cpp
	third_party/agg/src/agg_vpgen_clip_polyline.cpp
	third_party/agg/src/agg_vpgen_segmentator.cpp
)

set(_wb_warp
	libwarpsharp/src/complex.cpp
	libwarpsharp/src/FloatImage.cpp
	libwarpsharp/src/FloatKernel.cpp
	libwarpsharp/src/Gray8Image.cpp
	libwarpsharp/src/image_operations.cpp
	libwarpsharp/src/IntegerKernel.cpp
	libwarpsharp/src/MapImage.cpp
	libwarpsharp/src/RGB8Image.cpp
	libwarpsharp/src/SparseMatrix.cpp
	libwarpsharp/src/support.cpp
	libwarpsharp/src/WarpManager.cpp
)

function(_wb_read_dir dir out_var)
	set(found)
	# ALLOCATION_CHECK and USE_LZO are off, same as the Jamfile defaults.
	# Skip the source names inside those if blocks.
	set(skip 0)
	file(STRINGS "${_wb_root}/${dir}/source_files" lines)
	foreach(line IN LISTS lines)
		string(STRIP "${line}" line)
		if(line MATCHES "^if[ \t]")
			set(skip 1)
			continue()
		endif()
		if(skip)
			if(line MATCHES "^\\}")
				set(skip 0)
			endif()
			continue()
		endif()
		if(line MATCHES "^([A-Za-z0-9_.+-]+\\.(cpp|c))")
			list(APPEND found "${_wb_root}/${dir}/${CMAKE_MATCH_1}")
		endif()
	endforeach()
	set(${out_var} "${found}" PARENT_SCOPE)
endfunction()

set(_wb_layout
	third_party/liblayout/src/layout_core.cpp
	third_party/liblayout/src/layout_groups.cpp
	third_party/liblayout/src/layout_controls.cpp
	third_party/liblayout/src/layout_window.cpp
)

set(_wb_sources)
foreach(dir IN LISTS _wb_app_dirs _wb_common_dirs)
	_wb_read_dir("${dir}" _wb_one)
	list(APPEND _wb_sources ${_wb_one})
endforeach()
foreach(rel IN LISTS _wb_agg _wb_warp _wb_layout)
	list(APPEND _wb_sources "${_wb_root}/${rel}")
endforeach()
list(LENGTH _wb_sources _wb_count)
if(_wb_count LESS 300)
	message(FATAL_ERROR "WonderBrush source list is short (${_wb_count})")
endif()

kanso_port_program(WonderBrush
	PACKAGE_VERSION 2.1.2
	PACKAGE_SECTION media
	PACKAGE_CATEGORY Graphics-Design
	OUTPUT_NAME WonderBrush
	PACKAGE_SUMMARY "Vector and bitmap image editor"
	LIBS kanso_tracker_so kanso_translation_so freetype expat z
	RDEFS "${_wb_root}/WonderBrush/src/WonderBrush.rdef"
	DEFINES
		USE_LZO=0
		USE_COLORSPACES=0
		SLIM_GUI=0
		TARGET_PLATFORM_HAIKU
		BUILDING_LIBWARPSHARP=1
		MAJOR_APP_VERSION=2
		MIDDLE_APP_VERSION=1
		MINOR_APP_VERSION=2
)

# Jam does not compile these. Mark them so the port glob leaves them out.
# HEADER_FILE_ONLY is per path, so it covers both the archive and the module.
set(_wb_targets kanso_port_WonderBrush)
if(TARGET WonderBrush)
	list(APPEND _wb_targets WonderBrush)
endif()
get_target_property(_wb_glob kanso_port_WonderBrush SOURCES)
foreach(src IN LISTS _wb_glob)
	if(NOT src IN_LIST _wb_sources)
		set_source_files_properties("${src}" PROPERTIES HEADER_FILE_ONLY TRUE)
	endif()
endforeach()

if(NOT DEFINED _WB_FREETYPE_INCLUDE)
	execute_process(
		COMMAND ${CMAKE_CXX_COMPILER} -print-sysroot
		OUTPUT_VARIABLE _wb_sysroot
		OUTPUT_STRIP_TRAILING_WHITESPACE)
	set(_WB_FREETYPE_INCLUDE "${_wb_sysroot}/usr/include/freetype2")
endif()

set(_wb_quote)
foreach(dir IN LISTS _wb_app_dirs _wb_common_dirs)
	list(APPEND _wb_quote "${_wb_root}/${dir}")
endforeach()

set(_wb_system
	"${_wb_root}/third_party/liblayout/headers"
	"${_wb_root}/libwarpsharp/src"
	"${_wb_root}/third_party/agg/font_freetype"
	"${_wb_root}/third_party/agg/include"
	"${_WB_FREETYPE_INCLUDE}"
)

foreach(tgt IN LISTS _wb_targets)
	target_include_directories(${tgt} PRIVATE ${_wb_system})
	foreach(dir IN LISTS _wb_quote)
		target_compile_options(${tgt} PRIVATE "-iquote${dir}")
	endforeach()
	# version.h pastes this on the end of the version string, so the
	# macro value has to be a string literal, quotes included.
	target_compile_options(${tgt} PRIVATE "-DAPP_VERSION_SUFFIX=\"Haiku\"")
endforeach()

set(_wb_agg_abs)
foreach(rel IN LISTS _wb_agg)
	list(APPEND _wb_agg_abs "${_wb_root}/${rel}")
endforeach()
set_source_files_properties(${_wb_agg_abs} PROPERTIES COMPILE_OPTIONS "-w")

set(_wb_layout_abs)
foreach(rel IN LISTS _wb_layout)
	list(APPEND _wb_layout_abs "${_wb_root}/${rel}")
endforeach()
set_source_files_properties(${_wb_layout_abs}
	PROPERTIES COMPILE_DEFINITIONS BUILDING_LIBLAYOUT=1)

# VectorPath.cpp uses FLT_MAX and does not include <cfloat>.
set_source_files_properties(
	"${_wb_root}/WonderBrush/src/tools/shape/VectorPath.cpp"
	PROPERTIES COMPILE_OPTIONS "-include;cfloat")
