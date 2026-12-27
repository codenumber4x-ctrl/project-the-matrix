# Project The Matrix

## Who this is for

Our primary customer is Clone Robotics, which develops humanoid robots with a
human-like skeleton driven by artificial muscles. This is the kind of robot we are
developing for: a flexible, muscle-driven body, not rigid links with ideal joint motors.
Our engineers will use the platform to support that research.

## Why we use human muscle models

The first actuator system in the platform is modelled on human skeletal muscle.

- **Close match:** the target actuators are human-like muscles, so human muscle is a
  close stand-in for them.
- **Well tested:** human muscle models are established and have been tested extensively.
- **Many benchmarks:** human muscle is widely studied, so there is a large body of
  published data to validate our solvers against.
- **No proprietary details needed:** we can develop and validate using only published
  models and data.

The platform itself stays robot- and actuator-agnostic. Other actuators come later.

## Stand-in body: Z-Anatomy

We use [Z-Anatomy](https://github.com/Z-Anatomy/Models-of-human-anatomy), an open 3D
atlas of human anatomy, in place of a Clone robot. Its bones, muscles, and skin are our
reference body.

- **Why:** proprietary Clone details must not be shared with an LLM, so all planning and
  development here uses this public model instead.
- **Licence:** CC BY-SA 4.0, so attribution is required and adapted models must be shared
  under the same terms. Keep the models and anything derived from them separate from the
  platform's code.
- **Exceptions:** the inner-ear and kidney models are non-commercial. Do not use them.

## Confidentiality

Naming Clone Robotics and saying "human-like muscles" is fine. Never record details of
their proprietary work here: no unpublished designs, equations, parameters, or
measurements. Do not ask for them either. Use published human muscle models and data.
