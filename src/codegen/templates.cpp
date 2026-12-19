/*
 * Copyright (c) 2026, Heng Yuan
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "codegen/templates.hpp"

#include "codegen/templates_data.hpp"

#include <inja/inja.hpp>

namespace cookcc::codegen
{
    std::string
    render (const std::string& name, const json& data)
    {
        inja::Environment env;
        // an include is always one of these templates, never a file
        env.set_search_included_templates_in_files (false);
        // no empty line for a comment
        env.set_trim_blocks (true);
        for (const TemplateText& t : TEMPLATES)
        {
            env.include_template (t.name, env.parse (t.text));
        }
        return env.render ("## include \"" + name + "\"\n", data);
    }
}
