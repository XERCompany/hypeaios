#include "kernel/hxrt/apps/builtins.h"

#include "kernel/hxrt/apps/dxbg.h"
#include "kernel/hxrt/hxrt.h"
#include "kernel/serial.hpp"

namespace hype::hxrt {

    void hxrt_register_builtins() noexcept {
        serial::write("hxrt reg=");
        serial::write(hxrt_register(speedstart_app()) ? "SpeedStart" : "fail");
        serial::write_char(',');
        serial::write(hxrt_register(hxsettings_app()) ? "HxSettings" : "fail");
        serial::write_char(',');
        serial::write(hxrt_register(hxabout_app()) ? "HxAbout" : "fail");
        serial::write_char(',');
        hxabout_register_xau();
        serial::write(hxrt_register(revdbg_app()) ? "RevDBGService" : "fail");
        serial::write_char(',');
        serial::write(hxrt_register(dxbg_app()) ? "DXBackgroundDesktop"
                                              : "fail");
        serial::write_char(',');
        serial::write(hxrt_register(gdxfdemo_app()) ? "GDXFDemo" : "fail");
        serial::write_char(',');
        hxshell_register_xau();
        hxshell_subscribe_input();
        serial::write_line(hxrt_register(hxshell_app()) ? "HxShell"
                                                      : "fail");
        serial::write_line(hxrt_register(hxfiles_app()) ? "HxFiles"
                                                      : "fail");
        hxfiles_register_xau();
        hxrt_register(hxedit_app());
        hxedit_register_xau();
        hxrt_register(hxview_app());
        hxview_register_xau();
        hxrt_register(hxsmart_app());
        hxsmart_register_xau();
        hxrt_register(dynamicpipe_app());
        hxrt_register(audioplayer_app());
        hxrt_register(audioprovider_app());
        hxrt_register(audiodevice_app());
        hxrt_register(shellenginepanel_app());
        hxrt_register(system_app());
        dynamicpipe_selftest();
        panel_register_xau();
        audioproc_autostart();
    }

}
