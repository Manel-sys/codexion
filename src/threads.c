/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   threads.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 20:47:11 by manferre          #+#    #+#             */
/*   Updated: 2026/12/09 16:06:26 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	join_coders(t_sim *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}

static int	abort_start(t_sim *sim, int created)
{
	set_stop(sim);
	begin_sim(sim);
	join_coders(sim, created);
	return (1);
}

int	start_threads(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.nbr_coders)
	{
		if (pthread_create(&sim->coders[i].thread, NULL, coder_routine,
				&sim->coders[i]))
			return (abort_start(sim, i));
		i++;
	}
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim))
		return (abort_start(sim, sim->params.nbr_coders));
	return (0);
}

void	join_threads(t_sim *sim)
{
	join_coders(sim, sim->params.nbr_coders);
	pthread_join(sim->monitor, NULL);
}
