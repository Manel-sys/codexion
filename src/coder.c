/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 17:40:17 by manferre          #+#    #+#             */
/*   Updated: 2026/12/10 15:20:41 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static unsigned	long	first_ticket(t_coder *coder)
{
	if (coder->id % 2 == 0)
		return (coder->id / 2 - 1);
	return (coder->sim->params.nbr_coders / 2 + (coder->id - 1) / 2);
}

void	submit_first_requests(t_sim *sim)
{
	int			i;
	t_request	req;

	if (sim->params.nbr_coders < 2)
		return ;
	i = 0;
	while (i < sim->params.nbr_coders)
	{
		req.coder = &sim->coders[i];
		req.deadline = sim->start_time + sim->params.time_to_burnout;
		req.ticket = first_ticket(&sim->coders[i]);
		pthread_mutex_lock(&sim->coders[i].low->mutex);
		pthread_mutex_lock(&sim->coders[i].high->mutex);
		heap_push(&req.coder->low->heap, &req);
		heap_push(&req.coder->high->heap, &req);
		pthread_mutex_unlock(&sim->coders[i].high->mutex);
		pthread_mutex_unlock(&sim->coders[i].low->mutex);
		i++;
	}
}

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
		if (!wait_for_dongles(coder))
			break ;
		if (do_compile(coder))
			break ;
		release_dongles(coder);
		if (debug_and_refactor(coder))
			break ;
		submit_request(coder);
	}
	return (NULL);
}
