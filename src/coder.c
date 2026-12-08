/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 17:40:17 by manferre          #+#    #+#             */
/*   Updated: 2026/12/08 19:26:48 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	submit_request(t_coder *coder)
{
	t_request	req;

	req.coder = coder;
	pthread_mutex_lock(&coder->mutex);
	req.deadline = coder->last_compile + coder->sim->params.time_to_burnout;
	pthread_mutex_unlock(&coder->mutex);
	req.ticket = take_ticket(coder->sim);
	pthread_mutex_lock(&coder->low->mutex);
	pthread_mutex_lock(&coder->high->mutex);
	heap_push(&coder->low->heap, &req);
	heap_push(&coder->high->heap, &req);
	pthread_mutex_unlock(&coder->high->mutex);
	pthread_mutex_unlock(&coder->low->mutex);
}

static void	single_coder(t_coder *coder)
{
	pthread_mutex_lock(&coder->low->mutex);
	coder->low->held = 1;
	pthread_mutex_unlock(&coder->low->mutex);
	log_state(coder, "has taken a dongle");
	pthread_mutex_lock(&coder->mutex);
	while (!is_sim_stopped(coder->sim))
		pthread_cond_wait(&coder->cond, &coder->mutex);
	pthread_mutex_unlock(&coder->mutex);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	wait_for_start(coder->sim);
	if (is_sim_stopped(coder->sim))
		return (NULL);
	if (coder->low == coder->high)
		return (single_coder(coder), NULL);
	while (1)
	{
		submit_request(coder);
		if (!wait_for_dongles(coder))
			break ;
		if (do_compile(coder))
			break ;
		release_dongles(coder);
		if (debug_and_refactor(coder))
			break ;
	}
	return (NULL);
}
