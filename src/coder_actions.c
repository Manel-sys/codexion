/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_actions.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 17:53:37 by manferre          #+#    #+#             */
/*   Updated: 2026/12/08 21:12:03 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	coder_sleep(t_coder *coder, long duration)
{
	struct timespec	ts;
	long			end_time;

	end_time = get_curr_time() + duration;
	ms_to_timespec(end_time, &ts);
	pthread_mutex_lock(&coder->mutex);
	while (!is_sim_stopped(coder->sim) && get_curr_time() < end_time)
		pthread_cond_timedwait(&coder->cond, &coder->mutex, &ts);
	pthread_mutex_unlock(&coder->mutex);
	return (is_sim_stopped(coder->sim));
}

int	debug_and_refactor(t_coder *coder)
{
	log_state(coder, "is debugging");
	if (coder_sleep(coder, coder->sim->params.time_to_debug))
		return (1);
	log_state(coder, "is refactoring");
	if (coder_sleep(coder, coder->sim->params.time_to_refactor))
		return (1);
	return (0);
}

int	do_compile(t_coder *coder)
{
	pthread_mutex_lock(&coder->mutex);
	coder->last_compile = get_curr_time();
	pthread_mutex_unlock(&coder->mutex);
	log_state(coder, "has taken a dongle");
	log_state(coder, "has taken a dongle");
	log_state(coder, "is compiling");
	if (coder_sleep(coder, coder->sim->params.time_to_compile))
		return (1);
	pthread_mutex_lock(&coder->mutex);
	coder->cnt_compiles++;
	pthread_mutex_unlock(&coder->mutex);
	return (0);
}

void	release_dongles(t_coder *coder)
{
	long		now;
	t_coder		*left;
	t_coder		*right;
	int			n;

	n = coder->sim->params.nbr_coders;
	pthread_mutex_lock(&coder->low->mutex);
	pthread_mutex_lock(&coder->high->mutex);
	now = get_curr_time();
	coder->low->held = 0;
	coder->low->cooldown_end = now + coder->sim->params.dongle_cooldown;
	coder->high->held = 0;
	coder->high->cooldown_end = now + coder->sim->params.dongle_cooldown;
	pthread_mutex_unlock(&coder->high->mutex);
	pthread_mutex_unlock(&coder->low->mutex);
	left = &coder->sim->coders[(coder->id - 2 + n) % n];
	right = &coder->sim->coders[coder->id % n];
	notify_coder(left);
	notify_coder(right);
}
