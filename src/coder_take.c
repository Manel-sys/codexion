/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_take.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 17:04:14 by manferre          #+#    #+#             */
/*   Updated: 2026/12/08 17:51:25 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	dongle_mine(t_dongle *dongle, t_coder *coder)
{
	t_request	*top;

	top = heap_peek(&dongle->heap);
	if (top != NULL && top->coder == coder && dongle->held == 0)
		return (1);
	return (0);
}

static void	take_both(t_coder *coder)
{
	heap_pop(&coder->low->heap);
	heap_pop(&coder->high->heap);
	coder->low->held = 1;
	coder->high->held = 1;
}

static int	try_take(t_coder *coder, long *retry_at)
{
	long	now;
	long	ready_at;
	int		taken;

	taken = 0;
	*retry_at = 0;
	pthread_mutex_lock(&coder->low->mutex);
	pthread_mutex_lock(&coder->high->mutex);
	if (dongle_mine(coder->low, coder) && dongle_mine(coder->high, coder))
	{
		now = get_curr_time();
		ready_at = coder->low->cooldown_end;
		if (coder->high->cooldown_end > ready_at)
			ready_at = coder->high->cooldown_end;
		if (now >= ready_at)
		{
			take_both(coder);
			taken = 1;
		}
		else
			*retry_at = ready_at;
	}
	pthread_mutex_unlock(&coder->high->mutex);
	pthread_mutex_unlock(&coder->low->mutex);
	return (taken);
}

static void	ms_to_timespec(long ms, struct timespec *ts)
{
	ts->tv_sec = ms / 1000;
	ts->tv_nsec = (ms % 1000) * 1000000;
}

int	wait_for_dongles(t_coder *coder)
{
	long			retry_at;
	struct timespec	ts;

	while (1)
	{
		if (is_sim_stopped(coder->sim))
			return (0);
		pthread_mutex_lock(&coder->mutex);
		coder->should_recheck = 0;
		pthread_mutex_unlock(&coder->mutex);
		if (try_take(coder, &retry_at))
			return (1);
		if (retry_at == 0)
			retry_at = get_curr_time() + 10;
		pthread_mutex_lock(&coder->mutex);
		if (coder->should_recheck == 0 && is_sim_stopped(coder->sim) == 0)
		{
			ms_to_timespec(retry_at, &ts);
			pthread_cond_timedwait(&coder->cond, &coder->mutex, &ts);
		}
		pthread_mutex_unlock(&coder->mutex);
	}
}
