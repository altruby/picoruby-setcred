load File.join(__dir__, "mrblib", "version.rb")

MRuby::Gem::Specification.new("picoruby-setcred") do |spec|
  spec.license = 'MIT'
  spec.author  = 'robert@r.uby.dev'
  spec.summary = 'picoruby + setcred(2) = picoruby-setcred'
  spec.version = SetCred::VERSION

  if build.picoruby?
    spec.require_name = "setcred"
    spec.add_dependency "mruby-errno",
                        github: "mruby/mruby",
                        branch: "master",
                        path: "mrbgems/mruby-errno"
  end

  spec.cc.flags << '-Wall'
  spec.cc.flags << '-Wpedantic'
end
