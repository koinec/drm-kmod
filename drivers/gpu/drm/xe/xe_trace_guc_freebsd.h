/* SPDX-License-Identifier: BSD-2=Clause-FreeBSD */
#if !defined(_XE_TRACE_GUC_FREEBSD_H_) || defined(TRACE_HEADER_MULTI_READ)
#define _XE_TRACE_GUC_FREEBSD_H_

#include <sys/param.h>
#include <sys/ktr.h>

#include <linux/types.h>

#include "xe_device_types.h"
#include "xe_guc_exec_queue_types.h"

static inline void
trace_xe_guc_ct_h2g_flow_control(struct xe_device *xe, u32 _head, u32 _tail,
		u32 size, u32 space, u32 len)
{
	CTR6(KTR_DRM,
		"xe_guc_ct_h2g_flow_control: xe=%p, _head=%u, _tail=%u, size=%u, space=%u, len=%u",
		xe, _head, _tail, size, space, len);
}


static inline void
trace_xe_guc_ct_g2h_flow_control(struct xe_device *xe, u32 _head, u32 _tail,
		u32 size, u32 space, u32 len)
{
	CTR6(KTR_DRM,
		"g2h flow control: dev=%s, head=%u, tail=%u, size=%u, space=%u, len=%u",
		xe, _head, _tail, size, space, len);
}

static inline void
trace_xe_guc_ctb_h2g(struct xe_device *xe, u8 gt_id, u32 action, u32 len, u32 _head, u32 tail)
{
	CTR6(KTR_DRM,
		"xe_guc_ctb_h2g: xe=%p, gt%d, action=0x%x, len=%u, _head=%u, tail=%u",
		xe, gt_id, action, len, _head, tail);
}

static inline void
trace_xe_guc_ctb_g2h(struct xe_device *xe, u8 gt_id, u32 action, u32 len, u32 _head, u32 tail)
{
	CTR6(KTR_DRM,
		"G2H CTB: dev=%s, gt%d: action=0x%x, len=%d, tail=%d, head=%d\n",
		xe, gt_id, action, len, _head, tail);
}

#endif
