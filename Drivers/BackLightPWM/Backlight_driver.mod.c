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
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0xcffcaf4c, "__platform_register_drivers" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x828ce6bb, "mutex_lock" },
	{ 0xe5a98ab5, "pwm_apply_might_sleep" },
	{ 0xde4bf88b, "__mutex_init" },
	{ 0x75cdd42a, "misc_register" },
	{ 0x9618ede0, "mutex_unlock" },
	{ 0xae353d77, "arm_copy_from_user" },
	{ 0x190c706c, "devm_pwm_get" },
	{ 0xd16b30af, "platform_unregister_drivers" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,backlight");
MODULE_ALIAS("of:N*T*Clqf,backlightC*");

MODULE_INFO(srcversion, "2C6A39BF935540476C96952");
