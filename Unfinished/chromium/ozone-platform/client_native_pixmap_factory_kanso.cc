#include "ui/ozone/platform/kanso/client_native_pixmap_factory_kanso.h"

#include "ui/ozone/common/stub_client_native_pixmap_factory.h"

namespace ui {

gfx::ClientNativePixmapFactory* CreateClientNativePixmapFactoryKanso() {
  return CreateStubClientNativePixmapFactory();
}

}  // namespace ui
