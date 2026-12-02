class Test < Picotest::Test
end

class FlagsTest < Test
  def test_flags
    assert_equal(
      {
        uid:    0x01,
        ruid:   0x02,
        svuid:  0x04,
        gid:    0x08,
        rgid:   0x10,
        svgid:  0x20,
        groups: 0x40,
        label:  0x80
      },
      SetCred.flags
    )
  end
end

class SetTest < Test
  def test_set_with_a_hash
    assert_nil SetCred.set({uid: 0})
  end

  def test_set_with_keyword_arguments
    assert_nil SetCred.set(uid: 0)
  end

  def test_set_with_a_string_key
    assert_nil SetCred.set({"uid" => 0})
  end

  def test_set_with_every_id
    assert_nil SetCred.set(uid: 0, ruid: 0, svuid: 0,
                           gid: 0, rgid: 0, svgid: 0)
  end

  def test_set_with_supplementary_groups
    assert_nil SetCred.set(groups: [0])
  end

  def test_set_with_no_supplementary_groups
    assert_nil SetCred.set(groups: [])
  end

  def test_set_with_an_alias
    assert_nil SetCred.set(supp_groups: [0])
  end

  def test_set_with_an_explicit_flag
    assert_nil SetCred.set({uid: 0}, SetCred.flags[:uid])
  end

  def test_set_without_credentials
    assert_nil SetCred.set({})
  end

  def test_set_with_an_unknown_credential
    assert_raise(ArgumentError) { SetCred.set(name: "example") }
  end

  def test_set_with_a_non_numeric_id
    assert_raise(TypeError) { SetCred.set(uid: "0") }
  end

  def test_set_with_a_negative_id
    assert_raise(ArgumentError) { SetCred.set(uid: -1) }
  end

  def test_set_with_an_id_that_does_not_fit
    assert_raise(ArgumentError) { SetCred.set(uid: 2**32) }
  end

  def test_set_with_a_non_array_group_list
    assert_raise(TypeError) { SetCred.set(groups: 0) }
  end

  def test_set_with_an_unknown_flag
    assert_raise(Errno::EINVAL) { SetCred.set({uid: 0}, 0x100) }
  end
end

##
# Each test class is run in its own process, so that
# the credentials that are dropped here cannot affect
# any of the other tests.
class TransitionTest < Test
  def test_transition
    # The tests run as root.
    assert_nil SetCred.set(uid: 65534, gid: 65534, groups: [65534])

    # Dropped: the effective user id is no longer 0.
    assert_raise(Errno::EPERM) { SetCred.set(uid: 0) }
    assert_raise(Errno::EPERM) { SetCred.set({uid: 0}, SetCred.flags[:uid]) }
  end
end
