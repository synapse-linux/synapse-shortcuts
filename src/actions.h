// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef SYNAPSE_SHORTCUTS_ACTIONS_H
#define SYNAPSE_SHORTCUTS_ACTIONS_H

#include <stdbool.h>
#include <stddef.h>

bool shortcut_action_id_valid(const char *value);
bool shortcut_action_exists(const char *id);
size_t shortcut_action_count(void);
int shortcut_action_invoke(const char *id);

#endif
