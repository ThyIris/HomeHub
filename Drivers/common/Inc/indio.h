#ifndef __INDIO_H
#define __INDIO_H

#include <linux/iio/iio.h>

#include "devs_init.h"

#define ICM20608_TEMP_SCALE		     326800000
#define ICM20608_INDIO_CHAN(_type, _channel2, _address, _scan_index)    \
    {   \
        .type = _type,  \
        .modified = 1,  \
        .channel2 = _channel2,  \
        .address = _address,    \
        .info_mask_separate = BIT(IIO_CHAN_INFO_RAW),   \
        .info_mask_shared_by_type = BIT(IIO_CHAN_INFO_SCALE),   \
        .scan_index = _scan_index,  \
        .scan_type = {  \
            .sign = 's',    \
            .realbits = 16, \
            .storagebits = 16,  \
            .shift = 0,     \
            .endianness = IIO_BE    \
        }   \
    }


void IIO_Info_Init(struct iio_info *indio_info);

#endif // !__INDIO_H