// Copyright (c) 2026, The Ombre Project
//
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification, are
// permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this list of
//    conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice, this list
//    of conditions and the following disclaimer in the documentation and/or other
//    materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its contributors may be
//    used to endorse or promote products derived from this software without specific
//    prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY
// EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
// MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL
// THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
// PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
// INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
// STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
// THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#pragma once
#include "chaingen.h"

/************************************************************************/
/* What signed checkpoints do to two chains (docs/SIGNED_CHECKPOINTS.md) */
/************************************************************************/
class signed_checkpoint_base: public test_chain_unit_base
{
protected:
  // `count` blocks on top of a block
  static std::vector<cryptonote::block> add_blocks(std::vector<test_event_entry>& events, test_generator& generator, const cryptonote::account_base& miner, const cryptonote::block& prev, size_t count);
  // one whose miner takes too much, which shows only when it is to go into the main chain
  static bool add_bad_block(std::vector<test_event_entry>& events, test_generator& generator, const cryptonote::account_base& miner_account, const cryptonote::block& prev);
  // all blocks of the test in the order in which generate() has made them; the genesis block is number 0
  static std::vector<cryptonote::block> get_blocks(const std::vector<test_event_entry>& events);
  static cryptonote::signed_checkpoint make_checkpoint(const cryptonote::block& block, const cryptonote::block& prev);
  static bool check(cryptonote::core& c, const cryptonote::block& top, uint64_t final_height, uint64_t pending_height, size_t alternative_blocks);
};

#define SIGNED_CHECKPOINT_TEST(name, ...) \
class name: public signed_checkpoint_base \
{ \
public: \
  name(); \
  bool generate(std::vector<test_event_entry>& events) const; \
  __VA_ARGS__ \
}
#define SIGNED_CHECKPOINT_CALLBACK(name) bool name(cryptonote::core& c, size_t ev_index, const std::vector<test_event_entry>& events)

// nothing up to a final checkpoint is undone, however much work the other chain has
SIGNED_CHECKPOINT_TEST(signed_checkpoint_final,
  SIGNED_CHECKPOINT_CALLBACK(sign);
  SIGNED_CHECKPOINT_CALLBACK(check_not_switched);
  SIGNED_CHECKPOINT_CALLBACK(check_switched);
  SIGNED_CHECKPOINT_CALLBACK(check_not_switched_again);
);

// the chain switches to the signed block when it comes, and less work is enough
SIGNED_CHECKPOINT_TEST(signed_checkpoint_pending,
  SIGNED_CHECKPOINT_CALLBACK(sign);
  SIGNED_CHECKPOINT_CALLBACK(check_not_switched);
  SIGNED_CHECKPOINT_CALLBACK(check_switched);
  SIGNED_CHECKPOINT_CALLBACK(check_extended);
);

// the signed block is there already, with two chains on top of it
SIGNED_CHECKPOINT_TEST(signed_checkpoint_known_branch,
  SIGNED_CHECKPOINT_CALLBACK(sign);
);

// a checkpoint must not contradict the last final one, nor the main chain at the block before it
SIGNED_CHECKPOINT_TEST(signed_checkpoint_refused,
  SIGNED_CHECKPOINT_CALLBACK(sign);
  SIGNED_CHECKPOINT_CALLBACK(check_not_switched);
);

// a signature does not make an invalid block valid
SIGNED_CHECKPOINT_TEST(signed_checkpoint_invalid_branch,
  bool check_block_verification_context(const cryptonote::block_verification_context& bvc, size_t event_idx, const cryptonote::block& blk) { return true; }
  SIGNED_CHECKPOINT_CALLBACK(sign);
  SIGNED_CHECKPOINT_CALLBACK(check_not_switched);
  SIGNED_CHECKPOINT_CALLBACK(check_still_works);
);

// after somebody has popped the signed block, the chain finds back to it
SIGNED_CHECKPOINT_TEST(signed_checkpoint_popped,
  SIGNED_CHECKPOINT_CALLBACK(sign_and_pop);
  SIGNED_CHECKPOINT_CALLBACK(check_other_chain);
  SIGNED_CHECKPOINT_CALLBACK(check_back);
);
