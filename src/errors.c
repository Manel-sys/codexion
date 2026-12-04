/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   errors.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 18:41:58 by manferre          #+#    #+#             */
/*   Updated: 2026/12/04 18:41:59 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	ft_usage_error(const char *msg)
{
	char	*usg_1;
	char	*usg_2;
	char	*usg_3;
	char	*usg_4;

	usg_1 = "./codexion <number_of_coders> <time_to_burnout (in ms)>";
	usg_2 = "<time_to_compile (in ms)> <time_to_debug (in ms)>";
	usg_3 = "<time_to_refactor (in ms)> <number_of_compiles_required>";
	usg_4 = "<dongle_cooldown (in ms)> <scheduler (fifo or edf)>";
	fprintf(stderr, "Error: %s\nUsage: ", msg);
	fprintf(stderr, "%s %s %s %s\n", usg_1, usg_2, usg_3, usg_4);
}
