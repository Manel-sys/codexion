/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sync.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 17:04:01 by manferre          #+#    #+#             */
/*   Updated: 2026/12/10 15:20:19 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	wait_for_start(t_sim *sim)
{
	pthread_mutex_lock(&sim->start_mutex);
	while (!(sim->start_flag))
		pthread_cond_wait(&sim->start_cond, &sim->start_mutex);
	pthread_mutex_unlock(&sim->start_mutex);
}

void	begin_sim(t_sim *sim)
{
	int	i;

	sim->start_time = get_curr_time();
	i = 0;
	while (i < sim->params.nbr_coders)
	{
		pthread_mutex_lock(&sim->coders[i].mutex);
		sim->coders[i].last_compile = sim->start_time;
		pthread_mutex_unlock(&sim->coders[i].mutex);
		i++;
	}
	submit_first_requests(sim);
	pthread_mutex_lock(&sim->start_mutex);
	sim->start_flag = 1;
	pthread_cond_broadcast(&sim->start_cond);
	pthread_mutex_unlock(&sim->start_mutex);
}

unsigned long	take_ticket(t_sim *sim)
{
	unsigned long	ticket;

	pthread_mutex_lock(&sim->tickets_mutex);
	ticket = sim->cnt_next_ticket;
	sim->cnt_next_ticket++;
	pthread_mutex_unlock(&sim->tickets_mutex);
	return (ticket);
}

void	notify_coder(t_coder *coder)
{
	pthread_mutex_lock(&coder->mutex);
	coder->should_recheck = 1;
	pthread_cond_signal(&coder->cond);
	pthread_mutex_unlock(&coder->mutex);
}
