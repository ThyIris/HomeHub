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
	{ 0x08877a06, "regmap_write" },
	{ 0xc181b7a4, "devm_request_threaded_irq" },
	{ 0x47311a75, "iio_push_event" },
	{ 0x33e46fc5, "devm_iio_triggered_buffer_setup_ext" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0xa63b7010, "iio_push_to_buffers" },
	{ 0x82ee90dc, "timer_delete_sync" },
	{ 0x92997ed8, "_printk" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x02196324, "__aeabi_idiv" },
	{ 0x02ad22e7, "_dev_err" },
	{ 0x8e865d3c, "arm_delay_ops" },
	{ 0xc38c83b8, "mod_timer" },
	{ 0xf1969a8e, "__usecs_to_jiffies" },
	{ 0x828ce6bb, "mutex_lock" },
	{ 0xa8d5e3b3, "driver_unregister" },
	{ 0x9386fcd0, "iio_trigger_set_immutable" },
	{ 0xfcc6c035, "iio_trigger_poll" },
	{ 0x33d8822b, "__devm_iio_device_register" },
	{ 0xde4bf88b, "__mutex_init" },
	{ 0xa31c5678, "devm_iio_device_alloc" },
	{ 0xdf237453, "timer_shutdown_sync" },
	{ 0x7b68fc27, "devm_iio_trigger_register" },
	{ 0xe707d823, "__aeabi_uidiv" },
	{ 0xb1c6e08b, "iio_get_time_ns" },
	{ 0x526c3a6c, "jiffies" },
	{ 0xdcd1ffd4, "regmap_read" },
	{ 0x9618ede0, "mutex_unlock" },
	{ 0xa6a7a2ad, "div_s64_rem" },
	{ 0xf54abc8a, "__spi_register_driver" },
	{ 0xaee1c3de, "regmap_bulk_read" },
	{ 0xc8e173ed, "_find_next_bit_le" },
	{ 0xf9ddb5d9, "timer_init_key" },
	{ 0x81fce3b8, "iio_trigger_notify_done" },
	{ 0xdf76bbeb, "iio_pollfunc_store_time" },
	{ 0x9ee901ea, "__devm_regmap_init_spi" },
	{ 0x26c23437, "__devm_iio_trigger_alloc" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("spi:lqf,icm20608");
MODULE_ALIAS("spi:icm20608");

MODULE_INFO(srcversion, "DE020ABDAC857C3673E69BA");
