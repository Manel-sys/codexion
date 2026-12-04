/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 18:39:14 by manferre          #+#    #+#             */
/*   Updated: 2026/12/04 18:41:50 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_parameters	params;

	if (parse(argc, argv, &params))
		return (1);
	printf("Compiles required: %d\n", params.compiles_required);
	printf("Cooldown required: %d\n", params.dongle_cooldown);
	return (0);
}
