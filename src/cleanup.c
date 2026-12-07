/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:11:32 by manferre          #+#    #+#             */
/*   Updated: 2026/12/07 13:50:48 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	free_dongles(t_sim *sim, int nb_heaps, int nb_mutexes)
{
	int	i;

	i = 0;
	while (i < nb_heaps)
	{
		heap_free(&sim->dongles[i].heap);
		i++;
	}
	i = 0;
	while (i < nb_mutexes)
	{
		pthread_mutex_destroy(&sim->dongles[i].mutex);
		i++;
	}
	free(sim->dongles);
	sim->dongles = NULL;
}

void	free_coders(t_sim *sim, int nb_mutexes, int nb_conds)
{
	int	i;

	i = 0;
	while (i < nb_mutexes)
	{
		pthread_mutex_destroy(&sim->coders[i].mutex);
		i++;
	}
	i = 0;
	while (i < nb_conds)
	{
		pthread_cond_destroy(&sim->coders[i].cond);
		i ++;
	}
	free(sim->coders);
	sim->coders = NULL;
}
