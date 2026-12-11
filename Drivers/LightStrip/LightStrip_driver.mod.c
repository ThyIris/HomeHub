#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x0b84d06c, "misc_deregister" },
	{ 0x5b8a6215, "devm_kmalloc" },
	{ 0x82565747, "gpiod_set_value" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0xcffcaf4c, "__platform_register_drivers" },
	{ 0x75cdd42a, "misc_register" },
	{ 0x28118cb6, "__get_user_1" },
	{ 0x80533419, "devm_gpiod_get" },
	{ 0xd16b30af, "platform_unregister_drivers" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,LightStrip");
MODULE_ALIAS("of:N*T*Clqf,LightStripC*");

MODULE_INFO(srcversion, "AC5693F42CA2134C6CCC4F5");
