/*
 *    Copyright 2026 Matej Šebo
 *
 *    This file is part of FOOM.
 *
 *    FOOM is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    FOOM is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with FOOM.  If not, see <http://www.gnu.org/licenses/>.
 */


#ifndef FOOM_CLI_COURSE_STEPS_H
#define FOOM_CLI_COURSE_STEPS_H

#include <QString>

#include "steps.h"

namespace OpenOrienteering {

class Map;

namespace Cli {

class Job;
struct Step;


/**
 * Returns true for the steps of course setting which are kept here:
 * "export-course-descriptions", "course-report" and "compare-courses".
 *
 * See "Headless runner" in the design notes.
 */
bool isCourseStep(const QString& name);

/**
 * Validates such a step; throws a JobError.
 */
void validateCourseStep(const Step& step, bool map_open);

/**
 * Runs such a step on the map, which was opened from the file of the path
 * (empty for a map which was made by the job).
 */
StepResult runCourseStep(Map& map, const QString& map_path, const Job& job, const Step& step);


}  // namespace Cli

}  // namespace OpenOrienteering

#endif
