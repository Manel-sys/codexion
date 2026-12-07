/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 12:20:15 by manferre          #+#    #+#             */
/*   Updated: 2026/12/07 13:48:38 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_dongles(t_sim *sim, t_parameters *params)
{
	int	i;

	i = 0;
	while (i < params->nbr_coders)
	{
		sim->dongles[i].held = 0;
		sim->dongles[i].cooldown_end = 0;
		if (pthread_mutex_init(&sim->dongles[i].mutex, NULL))
			return (free_dongles(sim, i, i), 1);
		if (heap_init(&sim->dongles[i].heap, 2, params->scheduler))
			return (free_dongles(sim, i, i + 1), 1);
		i++;
	}
	return (0);
}

static void	init_coders_dongles(t_sim *sim, int index, int nbr_coders)
{
	if (index < nbr_coders - 1)
	{
		sim->coders[index].low = &sim->dongles[index];
		sim->coders[index].high = &sim->dongles[index + 1];
	}
	else
	{
		sim->coders[index].low = &sim->dongles[0];
		sim->coders[index].high = &sim->dongles[index];
	}
}

static int	init_coders(t_sim *sim, t_parameters *params)
{
	int	i;

	i = 0;
	while (i < params->nbr_coders)
	{	
		sim->coders[i].id = i + 1;
		init_coders_dongles(sim, i, params->nbr_coders);
		sim->coders[i].sim = sim;
		sim->coders[i].cnt_compiles = 0;
		sim->coders[i].last_compile = 0;
		if (pthread_mutex_init(&sim->coders[i].mutex, NULL))
			return (free_coders(sim, i, i), 1);
		if (pthread_cond_init(&sim->coders[i].cond, NULL))
			return (free_coders(sim, i + 1, i), 1);
		sim->coders[i].should_recheck = 0;
		i++;
	}
	return (0);
}

int	init_sim(t_sim *sim, t_parameters *params)
{
	int	i;

	i = 0;
	sim->coders = malloc(sizeof(t_coder) * params->nbr_coders);
	sim->dongles = malloc(sizeof(t_dongle) * params->nbr_coders);
	if (sim->coders == NULL || sim->dongles == NULL)
		return (1);
	if (init_dongles(sim, params))
		return (1);
	
}
