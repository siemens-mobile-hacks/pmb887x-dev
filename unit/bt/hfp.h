#pragma once

#include "rfcomm.h"

bool hfp_hf_connect(struct rfcomm_session *session);
bool hfp_hf_open(struct acl_link *link, struct rfcomm_session *session);
