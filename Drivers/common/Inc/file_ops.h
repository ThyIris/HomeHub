#ifndef __FILE_OPS_H

#define __FILE_OPS_H

#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>

void FileOps_Init(struct file_operations * f_ops);

#endif // !__FILE_OPS_H