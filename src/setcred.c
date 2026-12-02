/*
** setcred.c - FreeBSD bindings for setcred(2)
**
** setcred(2) atomically changes any combination of
** the current process' credentials:
**
**   int setcred(u_int flags, const struct setcred
**       *wcred, size_t size);
**
** The flags argument selects which credentials to
** change.  The credentials given to SetCred.set()
** imply their own flags, which are OR'ed with any
** explicitly requested ones, and the size argument
** is always the size of the struct setcred that
** was filled in and passed along.
*/

#include <sys/types.h>
#include <sys/ucred.h>
#include <sys/mac.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <mruby.h>
#include <mruby/array.h>
#include <mruby/error.h>
#include <mruby/hash.h>
#include <mruby/numeric.h>
#include <mruby/string.h>

/*
** The largest value that a uid_t or a gid_t can hold.
*/
#define MRB_SETCRED_ID_MAX ((uint64_t)UINT32_MAX)

/*
** Returns key (a Symbol or String) as a String.
*/
static mrb_value
mrb_setcred_key_to_s(mrb_state *mrb, mrb_value key)
{
  if (mrb_symbol_p(key))
    return mrb_sym_str(mrb, mrb_symbol(key));
  return mrb_string_type(mrb, key);
}

/*
** Returns val as an ID, raising unless it is an
** Integer that a uid_t or a gid_t can hold.
*/
static mrb_int
mrb_setcred_id(mrb_state *mrb, mrb_value val, const char *name)
{
  mrb_int id = mrb_as_int(mrb, val);

  if (id < 0 || (uint64_t)id > MRB_SETCRED_ID_MAX) {
    mrb_raisef(mrb, E_ARGUMENT_ERROR, "%s is out of range: %i", name, id);
  }
  return id;
}

/*
** Returns val as an array of gid_t, which must be
** freed with mrb_free(3), and sets *nb to the
** number of groups in it.
*/
static gid_t*
mrb_setcred_groups(mrb_state *mrb, mrb_value val, const char *name, mrb_int *nb)
{
  gid_t *groups;
  mrb_int len, i;

  if (!mrb_array_p(val)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "%s is not an Array", name);
  }

  /*
  ** Every ID is validated before allocating, so that
  ** a raise cannot leak.
  */
  len = RARRAY_LEN(val);
  for (i = 0; i < len; i++) {
    (void)mrb_setcred_id(mrb, mrb_ary_ref(mrb, val, i), name);
  }

  groups = (gid_t*)mrb_malloc(mrb, sizeof(gid_t) * (size_t)(len > 0 ? len : 1));
  for (i = 0; i < len; i++) {
    groups[i] = (gid_t)mrb_as_int(mrb, mrb_ary_ref(mrb, val, i));
  }

  *nb = len;
  return groups;
}

/*
** Returns val as the MAC label that it names, which
** must be freed with mac_free(3).
*/
static mac_t
mrb_setcred_label(mrb_state *mrb, mrb_value val)
{
  mrb_value str = mrb_string_type(mrb, val);
  mac_t label;

  if (mac_from_text(&label, mrb_string_value_cstr(mrb, &str)) == -1) {
    mrb_sys_fail(mrb, "mac_from_text");
  }
  return label;
}

/*
** Changes the credentials in the given Hash,
** atomically.
**
** Credentials are named by a Symbol or a String
** key; the flags that setcred(2) needs are inferred
** from the keys that are present, then OR'ed with
** flags.
*/
static mrb_value
mrb_setcred_set(mrb_state *mrb, mrb_value self)
{
  struct setcred wcred = SETCRED_INITIALIZER;
  mrb_value hash, keys, groups_val, label_val;
  mrb_int flags = 0, len, i;
  gid_t *groups = NULL;
  mac_t label = NULL;
  int e;

  (void)self;
  mrb_get_args(mrb, "H|i", &hash, &flags);

  if (flags < 0 || (uint64_t)flags > UINT32_MAX) {
    mrb_raisef(mrb, E_ARGUMENT_ERROR, "flags is out of range: %i", flags);
  }

  groups_val = label_val = mrb_nil_value();

  keys = mrb_hash_keys(mrb, hash);
  len = RARRAY_LEN(keys);
  for (i = 0; i < len; i++) {
    mrb_value key = mrb_ary_ref(mrb, keys, i);
    mrb_value val = mrb_hash_get(mrb, hash, key);
    mrb_value key_str = mrb_setcred_key_to_s(mrb, key);
    const char *name = mrb_string_value_cstr(mrb, &key_str);

    if (strcmp(name, "uid") == 0) {
      wcred.sc_uid = (uid_t)mrb_setcred_id(mrb, val, name);
      flags |= SETCREDF_UID;
    }
    else if (strcmp(name, "ruid") == 0) {
      wcred.sc_ruid = (uid_t)mrb_setcred_id(mrb, val, name);
      flags |= SETCREDF_RUID;
    }
    else if (strcmp(name, "svuid") == 0) {
      wcred.sc_svuid = (uid_t)mrb_setcred_id(mrb, val, name);
      flags |= SETCREDF_SVUID;
    }
    else if (strcmp(name, "gid") == 0) {
      wcred.sc_gid = (gid_t)mrb_setcred_id(mrb, val, name);
      flags |= SETCREDF_GID;
    }
    else if (strcmp(name, "rgid") == 0) {
      wcred.sc_rgid = (gid_t)mrb_setcred_id(mrb, val, name);
      flags |= SETCREDF_RGID;
    }
    else if (strcmp(name, "svgid") == 0) {
      wcred.sc_svgid = (gid_t)mrb_setcred_id(mrb, val, name);
      flags |= SETCREDF_SVGID;
    }
    else if (strcmp(name, "groups") == 0 ||
             strcmp(name, "supp_groups") == 0) {
      groups_val = val;
      flags |= SETCREDF_SUPP_GROUPS;
    }
    else if (strcmp(name, "label") == 0 ||
             strcmp(name, "mac_label") == 0) {
      label_val = val;
      flags |= SETCREDF_MAC_LABEL;
    }
    else {
      mrb_raisef(mrb, E_ARGUMENT_ERROR, "unknown credential: %s", name);
    }
  }

  /*
  ** Converted only once the whole Hash has been
  ** validated, so that a raise cannot leak either
  ** of them.
  */
  if (!mrb_nil_p(label_val)) {
    label = mrb_setcred_label(mrb, label_val);
    wcred.sc_label = label;
  }
  if (!mrb_nil_p(groups_val)) {
    mrb_int nb = 0;

    groups = mrb_setcred_groups(mrb, groups_val, "groups", &nb);
    wcred.sc_supp_groups = groups;
    wcred.sc_supp_groups_nb = (u_int)nb;
  }

  if (setcred((u_int)flags, &wcred, sizeof(wcred)) == -1) {
    e = errno;
    mrb_free(mrb, groups);
    if (label) mac_free(label);
    errno = e;
    mrb_sys_fail(mrb, "setcred");
  }

  mrb_free(mrb, groups);
  if (label) mac_free(label);
  return mrb_nil_value();
}

/*
** Returns the flag for each credential, as a Hash.
*/
static mrb_value
mrb_setcred_flags(mrb_state *mrb, mrb_value self)
{
  mrb_value flags = mrb_hash_new(mrb);

  (void)self;
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "uid")),
               mrb_fixnum_value(SETCREDF_UID));
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "ruid")),
               mrb_fixnum_value(SETCREDF_RUID));
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "svuid")),
               mrb_fixnum_value(SETCREDF_SVUID));
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "gid")),
               mrb_fixnum_value(SETCREDF_GID));
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "rgid")),
               mrb_fixnum_value(SETCREDF_RGID));
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "svgid")),
               mrb_fixnum_value(SETCREDF_SVGID));
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "groups")),
               mrb_fixnum_value(SETCREDF_SUPP_GROUPS));
  mrb_hash_set(mrb, flags, mrb_symbol_value(mrb_intern_cstr(mrb, "label")),
               mrb_fixnum_value(SETCREDF_MAC_LABEL));
  return flags;
}

void
mrb_picoruby_setcred_gem_init(mrb_state *mrb)
{
  struct RClass *setcred_cls;

  setcred_cls = mrb_define_class(mrb, "SetCred", mrb->object_class);
  mrb_define_class_method(mrb, setcred_cls, "set", mrb_setcred_set,
                          MRB_ARGS_ARG(1, 1));
  mrb_define_class_method(mrb, setcred_cls, "flags", mrb_setcred_flags,
                          MRB_ARGS_NONE());
}

void
mrb_picoruby_setcred_gem_final(mrb_state *mrb)
{
  (void)mrb;
}
