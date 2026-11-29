/* SPDX-License-Identifier: GPL-2.0 */
/*
 * memory buffer pool support
 */
#ifndef _LINUXKPI_LINUX_MEMPOOL_H
#define _LINUXKPI_LINUX_MEMPOOL_H

#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/kmemleak.h>

typedef struct mempool_s {
	spinlock_t lock;
	int min_nr;
	int curr_nr;
	void **elements;

	size_t size;
	wait_queue_head_t wait;
} mempool_t;


static inline bool
mempool_initialized(mempool_t *pool)
{
	return pool->elements != NULL;
}

static inline void
mempool_exit(mempool_t *pool)
{
	while (pool->curr_nr) {
		void *element = pool->elements[--pool->curr_nr];
		kfree(element);
	}
	kfree(pool->elements);
	pool->elements = NULL;
}

static inline int
mempool_init_kmalloc_pool(mempool_t *pool, int min_nr, size_t size)
{
	spin_lock_init(&pool->lock);
	pool->min_nr	= min_nr;
	pool->size = size;
	init_waitqueue_head(&pool->wait);

	pool->elements = kmalloc_array_node(min_nr, sizeof(void *), GFP_KERNEL, NUMA_NO_NODE);
	if (!pool->elements)
		return -ENOMEM;

	while (pool->curr_nr < pool->min_nr) {
		void *element;

		element = kmalloc(size, GFP_KERNEL);
		if (unlikely(!element)) {
			mempool_exit(pool);
			return -ENOMEM;
		}

		pool->elements[pool->curr_nr++] = element;
	}

	return 0;
}

static inline void
*mempool_alloc(mempool_t *pool, gfp_t gfp_mask)
{
	void *element;
	unsigned long flags;
	wait_queue_entry_t wait;
	gfp_t gfp_temp;

	might_alloc(gfp_mask);

	gfp_mask |= __GFP_NOMEMALLOC;
	gfp_mask |= __GFP_NORETRY;
	gfp_mask |= __GFP_NOWARN;
	gfp_temp = gfp_mask & ~(__GFP_IO);

repeat_alloc:

	element = kmalloc(pool->size, gfp_temp);
	if (likely(element != NULL))
		return element;

	spin_lock_irqsave(&pool->lock, flags);
	if (likely(pool->curr_nr)) {
		element = pool->elements[--pool->curr_nr];
		spin_unlock_irqrestore(&pool->lock, flags);

		smp_wmb();

		kmemleak_update_trace(element);
		return element;
	}

	if (gfp_temp != gfp_mask) {
		spin_unlock_irqrestore(&pool->lock, flags);
		gfp_temp = gfp_mask;
		goto repeat_alloc;
	}

	init_wait_entry(&wait, 0);
	prepare_to_wait(&pool->wait, &wait, TASK_UNINTERRUPTIBLE);

	spin_unlock_irqrestore(&pool->lock, flags);

	io_schedule_timeout(5*HZ);

	finish_wait(&pool->wait, &wait);
	goto repeat_alloc;
}

static inline void
mempool_free(void *element, mempool_t *pool)
{
	unsigned long flags;

	if (unlikely(element == NULL))
		return;

	smp_rmb();

	if (unlikely(READ_ONCE(pool->curr_nr) < pool->min_nr)) {
		spin_lock_irqsave(&pool->lock, flags);
		if (likely(pool->curr_nr < pool->min_nr)) {

			pool->elements[pool->curr_nr++] = element;

			spin_unlock_irqrestore(&pool->lock, flags);
			wake_up(&pool->wait);
			return;
		}
		spin_unlock_irqrestore(&pool->lock, flags);
	}
	kfree(element);
}

#endif /* _LINUXKPI_LINUX_MEMPOOL_H */
