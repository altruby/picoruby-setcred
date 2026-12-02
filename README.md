<p align="center">
  <a href="https://github.com/altruby/picoruby-setcred">
    <img src="daemon.png" width="200" height="200" border="0" alt="picoruby-setcred">
  </a>
</p>
<p align="center">
  <strong>picoruby-setcred</strong>
</p>

## About

[picoruby](https://picoruby.org/) + setcred(2) = picoruby-setcred.

This project provides bindings for the relatively 
new [setcred(2)](https://man.freebsd.org/setcred)
system call on FreeBSD-based systems. The system
call can be used as an alternative to suid binaries
since it can permit (at runtime) a transition of 
user credentials from one set to another. For 
example: a transition of the effective user id 
from 1001 to 0, or the reverse. 

## Install

##### make

In order to build this library, you will need both
a checkout of mruby and picoruby.  

    $ git clone --recurse-submodules https://github.com/picoruby/picoruby picoruby
    $ git clone https://github.com/altruby/picoruby-setcred
    $ cd picoruby-setcred
    $ make build
    $ mdo -u root ../picoruby/build/picoruby-setcred/bin/picoruby -e 'SetCred.set(uid: 1001)'

##### build_config.rb

The steps:

```sh
mkdir myapp
touch build_config.rb
cd ../picoruby
MRUBY_CONFIG=../myapp/build_config.rb rake
```

The configuration (`build_config.rb`):

```ruby
MRuby::Build.new("app") do |conf|
  conf.toolchain
  conf.gembox "default"
  conf.gem github: "altruby/picoruby-setcred", branch: "main"
end
```

## Quick start

##### sysctl

The [setcred(2)](https://man.freebsd.org/setcred) 
system call is restricted to root (dropping privileges)
and binaries who are added to `security.mac.do.exec_paths` 
with a matching rule for the desired transition in 
`security.mac.do.rules`. Otherwise errno may
be set and it will surface as a `SystemCallError`. 

##### SetCred.set

The [SetCred.set]() method transitions
user credentials from one set to another.
The lack of a credential implies that it
will not change. For example, when you set
`uid: 0` alone, all [other credentials](#credentials) 
remain the same and the effective user id
becomes 0 (root). A few examples:

```ruby
SetCred.set(uid: 0)
SetCred.set(uid: 0, gid: 0)
SetCred.set(uid: 0, gid: 0, groups: [0, 5])
```

##### SetCred.flags

The [SetCred.flags]() method returns a Hash
that contains the name of a credential as the 
key and the integer it references across the 
C boundary as the value. A few examples:

```ruby
p SetCred.flags
p SetCred.flags[:uid]
p SetCred.flags[:ruid]
p SetCred.flags.keys
# etc
```


##### Credentials

| key | credential |
| :-- | :-- |
| `uid` | effective user id |
| `ruid` | real user id |
| `svuid` | saved user id |
| `gid` | effective group id |
| `rgid` | real group id |
| `svgid` | saved group id |
| `groups` | supplementary groups |
| `label` | MAC label |

## License

[MIT License](https://choosealicense.com/licenses/mit/)
<br>
See [LICENSE](./LICENSE)
