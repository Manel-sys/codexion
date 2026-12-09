/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 16:42:54 by manferre          #+#    #+#             */
/*   Updated: 2026/12/09 21:04:05 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	log_state(t_coder *coder, const char *msg)
{
	long	elapsed;

	pthread_mutex_lock(&coder->sim->log_mutex);
	if (is_sim_stopped(coder->sim))
	{
		pthread_mutex_unlock(&coder->sim->log_mutex);
		return ;
	}
	elapsed = get_elapsed_time(coder->sim);
	printf("%ld %d %s\n", elapsed, coder->id, msg);
	pthread_mutex_unlock(&coder->sim->log_mutex);
}

void	log_burnout(t_sim *sim, t_coder *coder)
{
	long	elapsed;

	pthread_mutex_lock(&sim->log_mutex);
	if (is_sim_stopped(sim))
	{
		pthread_mutex_unlock(&sim->log_mutex);
		return ;
	}
	set_stop(sim);
	elapsed = get_elapsed_time(sim);
	printf("%ld %d burned out\n", elapsed, coder->id);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	log_compile(t_coder *coder)
{
	long	elapsed;
	int		id;

	pthread_mutex_lock(&coder->sim->log_mutex);
	if (is_sim_stopped(coder->sim))
	{
		pthread_mutex_unlock(&coder->sim->log_mutex);
		return ;
	}
	elapsed = get_elapsed_time(coder->sim);
	id = coder->id;
	printf("%ld %d has taken a dongle\n", elapsed, id);
	printf("%ld %d has taken a dongle\n", elapsed, id);
	printf("%ld %d is compiling\n", elapsed, id);
	pthread_mutex_unlock(&coder->sim->log_mutex);
}
