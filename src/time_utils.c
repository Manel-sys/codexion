/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time_utils.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 10:14:45 by manferre          #+#    #+#             */
/*   Updated: 2026/12/07 10:43:00 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_curr_time(void)
{
	struct timeval	curr;
	long			result;

	gettimeofday(&curr, NULL);
	result = (long)curr.tv_sec * 1000 + curr.tv_usec / 1000;
	return (result);
}

int	is_sim_stopped(t_sim *sim)
{
	int	stopped;

	pthread_mutex_lock(&sim->stop_mutex);
	stopped = sim->stop_flag;
	pthread_mutex_unlock(&sim->stop_mutex);
	return (stopped);
}

long	get_elapsed_time(t_sim *sim)
{
	return (get_curr_time() - sim->start_time);
}

int	sim_sleep(t_sim *sim, long duration)
{
	long	end_time;

	end_time = get_curr_time() + duration;
	while (1)
	{
		if (is_sim_stopped(sim))
			return (1);
		if (get_curr_time() >= end_time)
			return (0);
		usleep(500);
	}
}

void	set_stop(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_mutex);
	sim->stop_flag = 1;
	pthread_mutex_unlock(&sim->stop_mutex);
}
