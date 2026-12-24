# SPDX-License-Identifier: Apache-2.0
"""A second evaluator of the Groove spec language, written from
docs/language-design.md alone, using the standard library only."""

from .perform import heard, perform, sounds

__all__ = ["heard", "perform", "sounds"]
